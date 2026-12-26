// Msx.cpp: 0x8016E20C-0x80175D60 (the Euler/box helpers before it are u_8016D170.cpp and u_8016D6BC.cpp):
// level load/unload and effect lookup (FxFind, LevelLoaded), the music/sound system glue (snd* calls), and
// debug text output.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/os.h>
// The game was built against the MusyX 2.0.3 headers its library comes from (u16 SND_PARAMETER.ctrl:
// retail stores the controller numbers with sth).
#define MUSY_VERSION_MAJOR 2
#define MUSY_VERSION_MINOR 0
#define MUSY_VERSION_PATCH 3
#include <musyx/musyx.h>
#include <dolphin/dvd.h>
#include <dolphin/ai.h>
#include <dolphin/gx.h>
#include <string.h>
#include "game/types.h"

typedef short s16;

struct Actor;

extern "C" {
void* MemAlloc(int size, const char* file, int line);
void MemFree(void* p, const char* file, int line);
}
void DebugPrintf(const char* fmt, ...);
void ScreenPrintf(const char* fmt, ...);

// Name tables. Their strings open the unit's .rodata pool (0x80346A58, before "Msx.cpp" at +0xD4), in this order.
// Reverb preset names (0x803A7CA8), indexed by the reverb setting.
char* lbl_803A7CA8[17] = {
    "Default", "Hallway", "Small Room", "Med Room", "Large Stone Room", "Stone Hall", "Cave", "Large Cave",
    "Cathedral", "Tin Can", "Sewer Pipe", "Gymnasium", "Out of Cave", "Shower", "Out of Shower", "Outside",
    "No Reverb",
};
// Unreferenced in the DOL (no pointer to them survives); kept for their pool slots 0xAA-0xBB.
static const char* sLfoShapeNames[] = {"Sine", "Triangle"};
static const char* sOffOnNames[] = {"Off", "On"};
// Output mode names (0x803A8100, the tail of the 0x803A80E8 object).
static const char* sOutputModeNames[] = {"Mono", "Stereo", "Surround"};

// Streamed music playback: two mono ADPCM-decoded streams (left/right) fed from double buffers.
extern u32 lbl_804D4FB0;            // sample rate of the streams
extern SND_STREAMID lbl_804D5000;   // left stream
extern SND_STREAMID lbl_804D5004;   // right stream
extern void* lbl_804D5008;          // left buffer
extern void* lbl_804D500C;          // right buffer
extern u32 (*lbl_804D5010)(void* left, void* right, u32 n);   // decoder callback
extern u32 lbl_804D5014;
extern int lbl_804D5018;
extern int lbl_804D501C;
extern int lbl_804D5020;
extern int lbl_804D5024;
extern int lbl_804D5028;
extern int lbl_804D502C;
extern int lbl_804D5030;
extern int lbl_804D5034;
extern int lbl_804D5038;
extern int lbl_804D503C;
extern int lbl_804D2FC0;
extern int lbl_804D2FC4;
extern int lbl_804D2FCC;   // music volume (0..127)
extern int lbl_804D2FC8;   // effects volume (0..127)

// StreamSetPaused: a paused stream plays at sample rate 0.
extern "C" void fn_8016E20C(int playing) {
    u32 frq = 0;

    if (playing == 0) {
        frq = lbl_804D4FB0;
    }
    if (lbl_804D5008 != 0) {
        sndStreamFrq(lbl_804D5000, frq);
    }
    if (lbl_804D500C != 0) {
        sndStreamFrq(lbl_804D5004, frq);
    }
}

// StreamShutdown: frees both streams and their buffers.
extern "C" void fn_8016E270(void) {
    if (lbl_804D5000 != -1) {
        sndStreamFree(lbl_804D5000);
        lbl_804D5000 = -1;
    }
    if (lbl_804D5004 != -1) {
        sndStreamFree(lbl_804D5004);
        lbl_804D5004 = -1;
    }
    if (lbl_804D5008 != 0) {
        MemFree(lbl_804D5008, "Msx.cpp", 0x1119);
        lbl_804D5008 = 0;
    }
    if (lbl_804D500C != 0) {
        MemFree(lbl_804D500C, "Msx.cpp", 0x111F);
        lbl_804D500C = 0;
    }
}

static inline void StreamAllocBuffers(void) {
    u32 size = sndStreamAllocLength(0x1B90, 1);

    if (lbl_804D5008 == 0) {
        lbl_804D5008 = MemAlloc(size, "Msx.cpp", 0x10D5);
        if (lbl_804D5008 != 0) {
            lbl_804D500C = MemAlloc(size, "Msx.cpp", 0x10D8);
            if (lbl_804D500C == 0) {
                MemFree(lbl_804D5008, "Msx.cpp", 0x10DB);
                lbl_804D5008 = 0;
            }
        }
    }
    lbl_804D5000 = -1;
    lbl_804D5004 = -1;
}

extern "C" u32 fn_8016E5A4(void* b1, u32 n1, void* b2, u32 n2, u32 user);
extern "C" u32 fn_8016E578(void* b1, u32 n1, void* b2, u32 n2, u32 user);

// StreamStart: allocates the buffers if needed and starts both streams. left/right: rate followed by ADPCM info.
extern "C" void fn_8016E314(int* left, int* right, u32 (*decode)(void*, void*, u32)) {
    sndStreamAllocLength(0x1B90, 1);
    lbl_804D5010 = decode;
    if (lbl_804D5008 == 0) {
        StreamAllocBuffers();
    }
    if (lbl_804D5008 != 0 && lbl_804D500C != 0) {
        lbl_804D4FB0 = *left;
        lbl_804D5000 = sndStreamAllocEx(0xFF, lbl_804D5008, 0x1B90, *left, lbl_804D2FCC, 0, 0, 0, 0, 0, 1,
                                        fn_8016E5A4, 0, (SND_ADPCMSTREAM_INFO*)(left + 1));
        lbl_804D5004 = sndStreamAllocEx(0xFF, lbl_804D500C, 0x1B90, *right, lbl_804D2FCC, 0x7F, 0, 0, 0, 0, 1,
                                        fn_8016E578, 0, (SND_ADPCMSTREAM_INFO*)(right + 1));
    }
}

// StreamAlloc: allocates the stream buffers.
extern "C" void fn_8016E4C8(void) { StreamAllocBuffers(); }

// fn_8016E578: records the buffer halves for the right stream.
extern "C" u32 fn_8016E578(void* b1, u32 n1, void* b2, u32 n2, u32 user) {
    lbl_804D5030 = (int)b1;
    lbl_804D5034 = (int)b2;
    lbl_804D5038 = n1;
    lbl_804D503C = n2;
    return lbl_804D5014 > n1 + n2 ? n1 + n2 : lbl_804D5014;
}

// fn_8016E5A4: decodes both halves of the left stream's buffer through the decoder callback.
extern "C" u32 fn_8016E5A4(void* b1, u32 n1, void* b2, u32 n2, u32 user) {
    int off;
    lbl_804D5018 = (int)b1;
    lbl_804D501C = (int)b2;
    lbl_804D5020 = n1;
    lbl_804D5024 = n2;
    lbl_804D5028 = 0;
    lbl_804D502C = 0;
    off = (char*)b1 - (char*)lbl_804D5008;
    if ((int)lbl_804D5010((char*)lbl_804D5008 + off, (char*)lbl_804D500C + off, (n1 * 8) / 14) == 0) {
        lbl_804D5014 = 0;
        lbl_804D5028 = 1;
        return 0;
    }
    if (n2 != 0) {
        off = (char*)b2 - (char*)lbl_804D5008;
        if ((int)lbl_804D5010((char*)lbl_804D5008 + off, (char*)lbl_804D500C + off, (n2 * 8) / 14) == 0) {
            lbl_804D502C = 1;
            n2 = 0;
            DebugPrintf("*StreamUpdate : split case failed\n");
        }
    }
    return lbl_804D5014 = n1 + n2;
}

// SoundSetOutputMode: 0 mono, 1 stereo, 2 surround (the OS stays in stereo for surround).
extern "C" void fn_8016E6D8(int mode) {
    lbl_804D2FC0 = mode;
    lbl_804D2FC4 = mode;
    switch (mode) {
    case 0:
        sndOutputMode(SND_OUTPUTMODE_MONO);
        OSSetSoundMode(0);
        break;
    case 1:
        sndOutputMode(SND_OUTPUTMODE_STEREO);
        OSSetSoundMode(1);
        break;
    case 2:
        sndOutputMode(SND_OUTPUTMODE_SURROUND);
        OSSetSoundMode(1);
        break;
    }
}

// SoundGetOutputMode
extern "C" int fn_8016E758(void) { return lbl_804D2FC0; }

// Empty in retail.
void LevelSetSky(char* name) {}

extern "C" void fn_8016E764(void) {}

void ActorGetMatrix(Mtx34* out, const Actor* actor);

// A playing sound (0xA0 bytes); handles are (generation << 24) | slot index.
struct SoundSlot {
    int kind;         // 0x00: 0 free, 1 positional emitter
    int gen;          // 0x04
    int def;          // 0x08: index into the sound definitions (0x24 bytes each)
    int music;        // 0x0C
    u32 volume;       // 0x10
    int voice;        // 0x14
    SND_EMITTER emitter;   // 0x18
    SND_PARAMETER paraBuf[4];   // 0x68: controller list that params points to
    SND_PARAMETER_INFO params;   // 0x78: reverb send (0x5B) and filter (0x80) controllers
    void (*onStop)(void* arg);   // 0x80: called when the sound is stopped
    void* stopArg;               // 0x84
    int pos[3];       // 0x88
    int pad94;        // 0x94
    int dist;         // 0x98: distance to the nearest listener (fn_80175A90)
    int delay;        // 0x9C: frames until the next range check
};

struct SoundDef {
    int volume;       // 0x00
    int pan;          // 0x04
    int range;        // 0x08: audible distance
    f32 comp;         // 0x0C: distance fall-off curve of the emitter
    int minVolume;    // 0x10
    int baseVolume;   // 0x14
    int reverb;       // 0x18: MIDI controller 0x5B (reverb send) value
    int group;        // 0x1C: pause group
    u32 flags;        // 0x20: bit 0 = resumes after a pause
};

extern SoundSlot* lbl_804D4FBC;   // table of 256 slots
extern SoundDef* lbl_804D4F68;    // sound definitions
// A loaded song (0xC bytes).
struct Song {
    void* data;      // 0x00: the loaded song (0 when not loaded)
    SND_SEQID seq;   // 0x04: -1 when not playing
    int group;       // 0x08: sound group pushed for the song (-1 none)
};

extern Song* lbl_804D4F6C;   // songs
extern int lbl_804D4F54;     // number of songs
extern int lbl_804D3000;     // current song (-1 none)
extern int lbl_804D4FFC;     // music pause depth

extern void* lbl_804D4F30;      // sound data read buffer
extern int lbl_804D4F34;        // bytes read so far

extern int lbl_804D4FB4;   // the loader thread is running

extern "C" void fn_80170EFC(int song);
extern int lbl_804D4F38;   // sound group stack depth
extern int lbl_804D4F94;   // ARAM used by the pushed groups
extern int lbl_804D4F98;   // ARAM size of the top group
extern DVDFileInfo lbl_80488F64;   // the sound data file

extern SND_LISTENER lbl_8046F798;
// Listener position, velocity, heading and up vectors: this file's own .data (retail addresses them from the
// unit's data base lbl_803A7CA8 + 0x464..0x488); symbols.txt lists them as separate objects.
extern SND_FVECTOR lbl_803A810C;
extern SND_FVECTOR lbl_803A8118;
extern SND_FVECTOR lbl_803A8124;
extern SND_FVECTOR lbl_803A8130;
extern Mtx34 gListenerMatrices[4];
extern int lbl_804D4FB8;
extern int lbl_804D4F8C;

extern "C" void fn_80171F40(int* pos);
extern "C" int fn_80175A90(Vec3* out, int* pos, int* dist);

static inline int SoundSlotIndex(int h) {
    int idx;

    if (h != -1) {
        idx = h & 0xFFFFFF;
        if ((int)((u32)h >> 24) != lbl_804D4FBC[idx].gen) {
            return -1;
        }
        return idx;
    }
    return -1;
}

extern "C" bool sndFXAddFilterSetting2ParameterInfo(SND_PARAMETER_INFO* info, u8 filter, int param);
extern "C" bool sndFXSetFilter(SND_VOICEID vid, u8 filter, int param);

extern int lbl_804D2FE4;   // filter cutoff controller value (0x2000 = centre)
extern int lbl_804D2FE8;
extern int lbl_804D4FA4;   // filter enabled
extern int lbl_804D4FA8;
extern int lbl_804D2FD4;   // filter parameter
extern int lbl_804D2FDC;

// ---- Freeverb (Jezar at Dreampoint, public domain), built into this file: comb.hpp, allpass.hpp, revmodel.
// The tuning values and the class layouts are Freeverb's; this port's constructors also clear the members the
// original leaves alone, and its setters do not call update().

#define undenormalise(sample) if (((*(unsigned int*)&(sample)) & 0x7f800000) == 0) (sample) = 0.0f

const int numcombs = 8;
const int numallpasses = 4;
const float muted = 0;
const float fixedgain = 0.015f;
const float scalewet = 3;
const float scaledry = 2;
const float scaledamp = 0.4f;
const float scaleroom = 0.28f;
const float offsetroom = 0.7f;
const float initialroom = 0.5f;
const float initialdamp = 0.5f;
const float initialwet = 1 / scalewet;
const float initialdry = 0;
const float initialwidth = 1;
const float initialmode = 0;
const float freezemode = 0.5f;
const int stereospread = 23;

const int combtuningL1 = 1116;
const int combtuningR1 = 1116 + stereospread;
const int combtuningL2 = 1188;
const int combtuningR2 = 1188 + stereospread;
const int combtuningL3 = 1277;
const int combtuningR3 = 1277 + stereospread;
const int combtuningL4 = 1356;
const int combtuningR4 = 1356 + stereospread;
const int combtuningL5 = 1422;
const int combtuningR5 = 1422 + stereospread;
const int combtuningL6 = 1491;
const int combtuningR6 = 1491 + stereospread;
const int combtuningL7 = 1557;
const int combtuningR7 = 1557 + stereospread;
const int combtuningL8 = 1617;
const int combtuningR8 = 1617 + stereospread;
const int allpasstuningL1 = 556;
const int allpasstuningR1 = 556 + stereospread;
const int allpasstuningL2 = 441;
const int allpasstuningR2 = 441 + stereospread;
const int allpasstuningL3 = 341;
const int allpasstuningR3 = 341 + stereospread;
const int allpasstuningL4 = 225;
const int allpasstuningR4 = 225 + stereospread;

class comb {
public:
    comb();
    void setbuffer(float* buf, int size) {
        buffer = buf;
        bufsize = size;
    }
    inline float process(float inp);
    void mute() {
        for (int i = 0; i < bufsize; i++) {
            buffer[i] = 0;
        }
    }
    void setdamp(float val) {
        damp1 = val;
        damp2 = 1 - val;
    }
    void setfeedback(float val) { feedback = val; }

    float feedback;
    float filterstore;
    float damp1;
    float damp2;
    float* buffer;
    int bufsize;
    int bufidx;
};

inline float comb::process(float input) {
    float output;

    output = buffer[bufidx];
    undenormalise(output);
    filterstore = (output * damp2) + (filterstore * damp1);
    undenormalise(filterstore);
    buffer[bufidx] = input + (filterstore * feedback);
    if (++bufidx >= bufsize) {
        bufidx = 0;
    }
    return output;
}

class allpass {
public:
    allpass();
    void setbuffer(float* buf, int size) {
        buffer = buf;
        bufsize = size;
    }
    inline float process(float inp);
    void mute() {
        for (int i = 0; i < bufsize; i++) {
            buffer[i] = 0;
        }
    }
    void setfeedback(float val) { feedback = val; }

    float feedback;
    float* buffer;
    int bufsize;
    int bufidx;
};

inline float allpass::process(float input) {
    float output;
    float bufout;

    bufout = buffer[bufidx];
    undenormalise(bufout);
    output = -input + bufout;
    buffer[bufidx] = input + (bufout * feedback);
    if (++bufidx >= bufsize) {
        bufidx = 0;
    }
    return output;
}

class revmodel {
public:
    revmodel();
    void mute();
    void processreplace(float* inputL, float* inputR, float* outputL, float* outputR, long numsamples, int skip);
    void update();
    void setroomsize(float value) { roomsize = (value * scaleroom) + offsetroom; }
    void setdamp(float value) { damp = value * scaledamp; }
    void setwet(float value) { wet = value * scalewet; }
    void setdry(float value) { dry = value * scaledry; }
    void setwidth(float value) { width = value; }
    void setmode(float value) { mode = value; }
    float getmode() {
        if (mode >= freezemode) {
            return 1;
        } else {
            return 0;
        }
    }

    float gain;        // 0x00
    float roomsize, roomsize1;
    float damp, damp1;
    float wet, wet1, wet2;
    float dry;
    float width;
    float mode;        // 0x28
    comb combL[numcombs];          // 0x2C
    comb combR[numcombs];          // 0x10C
    allpass allpassL[numallpasses];   // 0x1EC
    allpass allpassR[numallpasses];   // 0x22C
    float bufcombL1[combtuningL1];    // 0x26C
    float bufcombR1[combtuningR1];
    float bufcombL2[combtuningL2];
    float bufcombR2[combtuningR2];
    float bufcombL3[combtuningL3];
    float bufcombR3[combtuningR3];
    float bufcombL4[combtuningL4];
    float bufcombR4[combtuningR4];
    float bufcombL5[combtuningL5];
    float bufcombR5[combtuningR5];
    float bufcombL6[combtuningL6];
    float bufcombR6[combtuningR6];
    float bufcombL7[combtuningL7];
    float bufcombR7[combtuningR7];
    float bufcombL8[combtuningL8];
    float bufcombR8[combtuningR8];
    float bufallpassL1[allpasstuningL1];
    float bufallpassR1[allpasstuningR1];
    float bufallpassL2[allpasstuningL2];
    float bufallpassR2[allpasstuningR2];
    float bufallpassL3[allpasstuningL3];
    float bufallpassR3[allpasstuningR3];
    float bufallpassL4[allpasstuningL4];
    float bufallpassR4[allpasstuningR4];
};

inline void revmodel::mute() {
    int i;

    if (getmode() >= freezemode) {
        return;
    }
    for (i = 0; i < numcombs; i++) {
        combL[i].mute();
        combR[i].mute();
    }
    for (i = 0; i < numallpasses; i++) {
        allpassL[i].mute();
        allpassR[i].mute();
    }
}

inline void revmodel::update() {
    int i;

    wet1 = wet * (width / 2 + 0.5f);
    wet2 = wet * ((1 - width) / 2);
    if (mode >= freezemode) {
        roomsize1 = 1;
        damp1 = 0;
        gain = muted;
    } else {
        roomsize1 = roomsize;
        damp1 = damp;
        gain = fixedgain;
    }
    for (i = 0; i < numcombs; i++) {
        combL[i].setfeedback(roomsize1);
        combR[i].setfeedback(roomsize1);
    }
    for (i = 0; i < numcombs; i++) {
        combL[i].setdamp(damp1);
        combR[i].setdamp(damp1);
    }
}

// A reverb preset (Freeverb parameters).
struct ReverbPreset {
    float room;
    float damp;
    float wet;
    float dry;
    float width;
};

extern revmodel lbl_8046F8FC;              // the reverb (defined at the end of the file)
extern ReverbPreset lbl_8046F8E8;          // current preset
extern ReverbPreset lbl_803A7CEC[3][17];   // presets per output mode
extern int lbl_804D4FC8;                   // current preset index
extern int lbl_804D4FCC;                   // current output mode

// SoundSlotSetParams: fills a positional sound's controller list (reverb send, filter value); true when the
// filter is on for this sound.
static inline int SoundSlotSetParams(SoundSlot* slot) {
    SND_PARAMETER_INFO* info = &slot->params;
    SoundDef* def = &lbl_804D4F68[slot->def];

    info->numPara = 2;
    info->paraArray[0].ctrl = 0x5B;
    info->paraArray[0].paraData.value7 = def->reverb;
    info->paraArray[1].ctrl = 0x80;
    info->paraArray[1].paraData.value14 = lbl_804D2FE4;
    if (lbl_804D4FA4 != 0 && def->reverb > 0) {
        sndFXAddFilterSetting2ParameterInfo(info, 1, lbl_804D2FD4);
        return 1;
    }
    return 0;
}

// SoundSetFilterLevel: level in [-1, 1] moves the filter controller around 0x2000 for every playing sound.
extern "C" void fn_8016E768(float level, int on) {
    int value;
    int off;
    int i;

    if (level > 1.0f) {
        level = 1.0f;
    } else if (level < -1.0f) {
        level = -1.0f;
    }
    if (on != 0) {
        value = (int)(8191.0f * level) + 0x2000;
    } else {
        value = 0x2000;
    }
    if (lbl_804D2FE4 != value) {
        lbl_804D2FE4 = value;
        lbl_804D2FE8 = value;
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind != 0) {
                if (slot->music == 0) {
                    if (SoundSlotSetParams(slot)) {
                        SND_VOICEID vid = sndEmitterVoiceID(&((SoundSlot*)((char*)lbl_804D4FBC + off))->emitter);
                        if (vid != -1) {
                            sndFXCtrl14(vid, 0x80, lbl_804D2FE4);
                        }
                    }
                } else if (lbl_804D4F68[slot->def].reverb > 0) {
                    sndFXCtrl14(slot->voice, 0x80, lbl_804D2FE4);
                }
            }
        }
    }
}

// SoundSetFilter: turns the filter on or off with a parameter for every playing sound.
extern "C" void fn_8016E910(int on, int param) {
    int enable;
    int off;
    u32 value;
    int i;

    if (lbl_804D4FA4 != on || lbl_804D2FD4 != param) {
        lbl_804D4FA4 = on;
        lbl_804D4FA8 = on;
        enable = on != 0;
        value = param;
        lbl_804D2FD4 = param;
        lbl_804D2FDC = param;
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind != 0) {
                if (slot->music == 0) {
                    if (SoundSlotSetParams(slot)) {
                        SND_VOICEID vid = sndEmitterVoiceID(&((SoundSlot*)((char*)lbl_804D4FBC + off))->emitter);
                        if (vid != -1) {
                            sndFXSetFilter(vid, enable, value);
                        }
                    }
                } else if (lbl_804D4F68[slot->def].reverb > 0) {
                    sndFXSetFilter(slot->voice, enable, value);
                }
            }
        }
    }
}

// ReverbSetPreset: applies preset `preset` of the current output mode unless it is already current. Inlined into
// fn_8016EA98 (which clears the current index first, leaving the `preset != -1` test) and into fn_80170348
// (preset 0, leaving `lbl_804D4FC8 != 0`).
static inline void ReverbSetPreset(int preset) {
    if (lbl_804D4FC8 != preset && preset >= 0 && (u32)preset < 17) {
        ReverbPreset* p = &lbl_803A7CEC[lbl_804D4FCC][preset];

        lbl_804D4FC8 = preset;
        lbl_8046F8E8 = *p;
        lbl_8046F8FC.setroomsize(p->room);
        lbl_8046F8FC.setdamp(p->damp);
        lbl_8046F8FC.setwet(p->wet);
        lbl_8046F8FC.setdry(p->dry);
        lbl_8046F8FC.setwidth(p->width);
        lbl_8046F8FC.update();
    }
}

// ReverbSetMode: re-applies the current preset for output mode `mode` (0 mono, 1 stereo, 2 surround).
extern "C" void fn_8016EA98(int mode) {
    if (mode > -1 && mode < 3) {
        int preset = lbl_804D4FC8;

        lbl_804D4FCC = mode;
        lbl_804D4FC8 = -1;
        ReverbSetPreset(preset);
    }
}

// ListenerPush: remembers up to four camera matrices.
extern "C" int fn_8016ECB8(Actor* camera) {
    if (lbl_804D4FB8 < 4) {
        ActorGetMatrix(&gListenerMatrices[lbl_804D4FB8], camera);
        lbl_804D4FB8++;
    }
    return 1;
}

// ListenerSet: sets up the sound listener from the camera.
extern "C" int fn_8016ED08(Actor* camera) {
    fn_80171F40((int*)((char*)camera + 0x24));
    ActorGetMatrix(&gListenerMatrices[0], camera);
    lbl_804D4FB8 = 1;
    if (lbl_804D4F8C != 0) {
        sndUpdateListener(&lbl_8046F798, &lbl_803A810C, &lbl_803A8118, &lbl_803A8124, &lbl_803A8130, 0x7F, 0);
    } else {
        sndAddListener(&lbl_8046F798, &lbl_803A810C, &lbl_803A8118, &lbl_803A8124, &lbl_803A8130, 350.0f, 350.0f,
                       0.015f, 0, 0x7F, 0);
        lbl_804D4F8C = 1;
    }
    return 1;
}

extern "C" void fn_8016EDD4(void) {}

// SoundSetPosition: moves a playing sound; returns 1 if the handle was valid and the sound is not music.
extern "C" int fn_8016EDD8(int handle, int* pos) {
    int idx = SoundSlotIndex(handle);

    if (idx > -1 && idx < 0x100) {
        SoundSlot* slot = &lbl_804D4FBC[idx];
        if (slot->kind != 0 && slot->music == 0) {
            slot->pos[0] = pos[0];
            slot->pos[1] = pos[1];
            slot->pos[2] = pos[2];
            if (lbl_804D4FBC[idx].kind == 1) {
                Vec3 p;
                Vec3 dir = {0.0f, 0.0f, 0.0f};
                fn_80175A90(&p, pos, &lbl_804D4FBC[idx].dist);
                sndUpdateEmitter(&lbl_804D4FBC[idx].emitter, (SND_FVECTOR*)&p, (SND_FVECTOR*)&dir,
                                 (u8)lbl_804D4FBC[idx].volume, 0);
            }
            return 1;
        }
    }
    return 0;
}

extern char** lbl_804D4F3C;   // sound names, by definition index
extern int lbl_804D4F70;      // sound debug output on

// SoundStop: stops a playing sound and runs its stop callback; returns 1 if the handle was valid.
extern "C" int fn_8016EEF4(int handle) {
    int idx = SoundSlotIndex(handle);

    if (idx > -1 && idx < 0x100) {
        if (lbl_804D4F70 != 0) {
            DebugPrintf("SndStop %d (%s)\n", handle, lbl_804D4F3C[lbl_804D4FBC[idx].def]);
        }
        if (lbl_804D4FBC[idx].kind == 1) {
            if (lbl_804D4FBC[idx].music == 0) {
                sndRemoveEmitter(&lbl_804D4FBC[idx].emitter);
            } else {
                sndFXKeyOff(lbl_804D4FBC[idx].voice);
            }
        }
        lbl_804D4FBC[idx].kind = 0;
        if (lbl_804D4FBC[idx].onStop != 0) {
            lbl_804D4FBC[idx].onStop(lbl_804D4FBC[idx].stopArg);
        }
        return 1;
    }
    return 0;
}

extern "C" int fn_8016F010(void) { return 0; }

// SoundSetVolume: volume is 12-bit fixed point (0x1000 = full).
extern "C" int fn_8016F018(int handle, int volume) {
    int idx = SoundSlotIndex(handle);

    if (idx > -1 && idx < 0x100 && lbl_804D4F68 != 0) {
        SoundDef* def = &lbl_804D4F68[lbl_804D4FBC[idx].def];
        if (lbl_804D4FBC[idx].music == 0) {
            int v = def->baseVolume;
            if (v > 0x7F) {
                v = 0x7F;
            }
            lbl_804D4FBC[idx].volume = (v * volume) / 0x1000;
        } else {
            int v = def->volume;
            if (v > 0x7F) {
                v = 0x7F;
            }
            lbl_804D4FBC[idx].volume = (v * volume) / 0x1000;
            sndFXCtrl(lbl_804D4FBC[idx].voice, 7, (u8)lbl_804D4FBC[idx].volume);
        }
    }
    return 0;
}

extern "C" int fn_8016F118(void) { return 0; }

// A built sound id (8 bytes): the MusyX effect id for a sound-table index.
struct SoundId {
    int fx;       // 0x00
    char* name;   // 0x04: offset into the string table until loaded
};

// A reverb entry of the sound data (0x1C bytes).
struct SoundReverb {
    int preset;   // 0x00: preset index (a name offset until loaded)
    int min[3];   // 0x04: the box the preset applies in
    int max[3];   // 0x10
};

extern SoundId* lbl_804D4FD8;   // built sound ids (0 when the sound data was not built)
extern int lbl_804D4FE0;        // number of built sound ids
extern SoundReverb* lbl_804D4FDC;   // reverb entries
extern int lbl_804D4FE4;            // number of reverb entries
extern "C" int fn_80175030(int fx, int* pos, void (*onStop)(void*), void* arg, int handle);

// SoundIdResolve: table index -> effect id (-1 if unknown).
static inline int SoundIdResolve(int id) {
    if (lbl_804D4FD8 == 0) {
        ScreenPrintf("Sound data was not built!\n");
        return -1;
    }
    if (id >= 0 && id < lbl_804D4FE0) {
        return lbl_804D4FD8[id].fx;
    }
    return -1;
}

// SoundPlay3d: plays a positional sound; onStop runs at once if it cannot play.
static inline int SoundPlay3dInline(int id, Vec3* pos, void (*onStop)(void*), void* arg) {
    int ipos[3];

    if (id == -1) {
        if (onStop != 0) {
            onStop(arg);
        }
        return -1;
    }
    if ((id & 0x80000000) == 0) {
        id = SoundIdResolve(id);
        if (id == -1) {
            if (onStop != 0) {
                onStop(arg);
            }
            return -1;
        }
    }
    ipos[0] = pos->x;
    ipos[1] = pos->y;
    ipos[2] = pos->z;
    return fn_80175030(id, ipos, onStop, arg, -1);
}

extern "C" int fn_8016F25C(int id, Vec3* pos, void (*onStop)(void*), void* arg);

// SoundPlay3dInt: integer position.
extern "C" int fn_8016F120(int id, int* pos) {
    Vec3 p;

    p.x = pos[0];
    p.y = pos[1];
    p.z = pos[2];
    return SoundPlay3dInline(id, &p, 0, 0);
}

extern "C" int fn_8016F25C(int id, Vec3* pos, void (*onStop)(void*), void* arg) {
    return SoundPlay3dInline(id, pos, onStop, arg);
}

// FxStart: plays a 2d sound.
extern "C" int FxStart(int id, void (*onStop)(void*), void* arg) {
    if (id == -1) {
        if (onStop != 0) {
            onStop(arg);
        }
        return -1;
    }
    if ((id & 0x80000000) == 0) {
        id = SoundIdResolve(id);
        if (id == -1) {
            if (onStop != 0) {
                onStop(arg);
            }
            return -1;
        }
    }
    return fn_80175030(id, 0, onStop, arg, -1);
}

// SoundGetKind: 0 when the handle is stale or the slot is free.
extern "C" int fn_8016F47C(int handle) {
    int idx = SoundSlotIndex(handle);

    if (idx >= 0 && idx < 0x100) {
        return lbl_804D4FBC[idx].kind;
    }
    return 0;
}

extern "C" void fn_801723B8(void);
extern int lbl_804D4F80;   // show the reverb zones
extern int lbl_804D4F84;   // show the reverb overlay

extern u32 lbl_804D4FA0;   // paused groups (bit per group)

// SoundGroupRestart: restarts the paused sounds of a group in their old slots.
static inline void SoundGroupRestart(int group) {
    int i;
    int off;

    for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
        SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
        if ((slot->kind == 2 || slot->kind == 3) && group == lbl_804D4F68[slot->def].group) {
            if (slot->music == 0) {
                fn_80175030(slot->def, slot->pos, slot->onStop, slot->stopArg, i);
            } else {
                fn_80175030(slot->def, 0, slot->onStop, slot->stopArg, i);
            }
            ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 1;
        }
    }
}

// SoundPauseGroup: pause != 0 stops the group's sounds (resumable ones are kept as paused), 0 restarts them.
// auto_inline off: retail calls it from fn_80173DD0/fn_80173DF8 (bl fn_8016F4DC) instead of inlining it.
#pragma auto_inline off
extern "C" int fn_8016F4DC(int pause, int group) {
    if (pause != 0) {
        int off;
        int i;

        lbl_804D4FA0 |= 1 << group;
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind == 1 && group == lbl_804D4F68[slot->def].group) {
                if (slot->music == 0) {
                    sndRemoveEmitter(&slot->emitter);
                } else {
                    sndFXKeyOff(slot->voice);
                }
                slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                if (lbl_804D4F68[slot->def].flags & 1) {
                    slot->kind = 2;
                } else {
                    slot->kind = 0;
                    if (((SoundSlot*)((char*)lbl_804D4FBC + off))->onStop != 0) {
                        ((SoundSlot*)((char*)lbl_804D4FBC + off))
                            ->onStop(((SoundSlot*)((char*)lbl_804D4FBC + off))->stopArg);
                    }
                }
            }
        }
    } else {
        lbl_804D4FA0 &= ~(1 << group);
        SoundGroupRestart(group);
    }
    return 1;
}
#pragma auto_inline on

// SoundPauseAll
extern "C" int fn_8016F6A0(int pause) {
    int off;
    int i;

    if (pause != 0) {
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind == 1) {
                if (slot->music == 0) {
                    sndRemoveEmitter(&slot->emitter);
                } else {
                    sndFXKeyOff(slot->voice);
                }
                slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                if (lbl_804D4F68[slot->def].flags & 1) {
                    slot->kind = 2;
                } else {
                    slot->kind = 0;
                    if (((SoundSlot*)((char*)lbl_804D4FBC + off))->onStop != 0) {
                        ((SoundSlot*)((char*)lbl_804D4FBC + off))
                            ->onStop(((SoundSlot*)((char*)lbl_804D4FBC + off))->stopArg);
                    }
                }
            }
        }
    } else {
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind == 2 && (lbl_804D4FA0 & (1 << lbl_804D4F68[slot->def].group)) == 0) {
                if (slot->music == 0) {
                    fn_80175030(slot->def, slot->pos, slot->onStop, slot->stopArg, i);
                } else {
                    fn_80175030(slot->def, 0, slot->onStop, slot->stopArg, i);
                }
                ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 1;
            }
        }
    }
    return 1;
}

// SoundSlotsClear: stops every playing sound and frees all slots.
static inline void SoundSlotsClear(void) {
    int i;
    int off;

    for (off = 0, i = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
        SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
        if (slot->kind == 1) {
            if (slot->music == 0) {
                sndRemoveEmitter(&slot->emitter);
            } else {
                sndFXKeyOff(slot->voice);
            }
            ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 0;
        } else {
            slot->kind = 0;
        }
    }
}

// SoundStopAll: also fades the master volume and drops the listener.
extern "C" void fn_8016F818(void) {
    SoundSlotsClear();
    sndMasterVolume(0, 0x20, 1, 1);
    if (lbl_804D4F8C != 0) {
        sndRemoveListener(&lbl_8046F798);
        lbl_804D4F8C = 0;
    }
}

// SoundDebugDraw
extern "C" void fn_8016F8EC(void) {
    if (lbl_804D4F80 != 0) {
        fn_801723B8();
    }
    if (lbl_804D4F84 != 0) {
        ScreenPrintf("Reverb %s (%d)\n", lbl_803A7CA8[lbl_804D4FC8], lbl_804D4FCC);
    }
}

extern SND_STUDIO_INPUT lbl_804D2FEC;   // effects studio input (vol follows the effects volume)
extern SND_STUDIO_INPUT lbl_804D2FF0;   // music studio input (vol follows the music volume)
extern int lbl_804D4F9C;   // show the ARAM overlay
extern int lbl_804D4F90;   // ARAM used by the common groups
extern int lbl_804D4F74;   // show the now-playing list
extern int lbl_804D4F78;   // also show the paused and out-of-range lists
extern int lbl_804D2FE0;   // requested 3d setup generation
extern int lbl_804D2FD8;   // applied 3d setup generation
extern int lbl_804D2FD0;   // fade-in pending
extern float lbl_804D4F88; // fade-in delay left
extern "C" void fn_8017575C(int frames);
extern "C" void fn_80171618(float dt);
extern "C" void fn_80173E20(void);

// SoundUpdate: applies changed settings (volumes, output mode, filter), restarts the playing sounds when the
// 3d setup changed, draws the debug overlays and runs the music.
extern "C" int fn_8016F950(float dt) {
    int off;
    int i;
    int n2d;
    int n3d;
    int col;

    if (lbl_804D2FC8 != lbl_804D2FEC.vol) {
        sndRemoveStudioInput(0, &lbl_804D2FEC);
        lbl_804D2FEC.vol = lbl_804D2FC8;
        sndAddStudioInput(0, &lbl_804D2FEC);
    }
    if (lbl_804D2FCC != lbl_804D2FF0.vol) {
        sndRemoveStudioInput(0, &lbl_804D2FF0);
        lbl_804D2FF0.vol = lbl_804D2FCC;
        sndAddStudioInput(0, &lbl_804D2FF0);
    }
    if (lbl_804D4F9C != 0) {
        ScreenPrintf("ARAM Common: %d\n     Level:  %d\n     Total:  %.2fm\n", lbl_804D4F90, lbl_804D4F94,
                     (lbl_804D4F90 + lbl_804D4F94) / 1048576.0f);
    }
    fn_8017575C(dt);
    if (lbl_804D2FC4 != lbl_804D2FC0) {
        fn_8016E6D8(lbl_804D2FC4);
    }
    if (lbl_804D2FDC != lbl_804D2FD4 || lbl_804D4FA8 != lbl_804D4FA4) {
        fn_8016E910(lbl_804D4FA8, lbl_804D2FDC);
    }
    if (lbl_804D2FE4 != lbl_804D2FE8) {
        fn_8016E768(lbl_804D2FE8 / 8191.0f - 1.0f, 1);
    }
    if (lbl_804D2FE0 != lbl_804D2FD8) {
        lbl_804D2FD8 = lbl_804D2FE0;
        for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
            SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->kind == 1) {
                if (slot->music == 0) {
                    sndRemoveEmitter(&slot->emitter);
                    slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                    fn_80175030(slot->def, slot->pos, slot->onStop, slot->stopArg, i);
                } else {
                    sndFXKeyOff(slot->voice);
                    slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                    fn_80175030(slot->def, 0, slot->onStop, slot->stopArg, i);
                }
                ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 1;
            }
        }
    }
    if (lbl_804D4F74 != 0 || lbl_804D4F78 != 0) {
        n2d = 0;
        n3d = 0;
        for (i = 0; i < 0x100; i++) {
            if (lbl_804D4FBC[i].kind == 1) {
                if (lbl_804D4FBC[i].music == 0) {
                    n3d++;
                } else {
                    n2d++;
                }
            }
        }
        ScreenPrintf("Now Playing (%d 2d, %d 3d):\n", n2d, n3d);
        col = 0;
        for (i = 0; i < 0x100; i++) {
            SoundSlot* slot = &lbl_804D4FBC[i];
            if (slot->kind == 1) {
                ScreenPrintf("  %s (%d)", lbl_804D4F3C[slot->def], slot->dist);
                if ((col & 1) == 1) {
                    ScreenPrintf("\n");
                }
                col++;
            }
        }
        ScreenPrintf("\n");
    }
    if (lbl_804D4F78 != 0) {
        ScreenPrintf("Paused:\n");
        col = 0;
        for (i = 0; i < 0x100; i++) {
            SoundSlot* slot = &lbl_804D4FBC[i];
            if (slot->kind == 2) {
                ScreenPrintf("  %s", lbl_804D4F3C[slot->def]);
                if ((col & 1) == 1) {
                    ScreenPrintf("\n");
                }
                col++;
            }
        }
        ScreenPrintf("\n");
        ScreenPrintf("Out of Range:\n");
        col = 0;
        for (i = 0; i < 0x100; i++) {
            SoundSlot* slot = &lbl_804D4FBC[i];
            if (slot->kind == 3) {
                ScreenPrintf("  %s", lbl_804D4F3C[slot->def]);
                if ((col & 1) == 1) {
                    ScreenPrintf("\n");
                }
                col++;
            }
        }
        ScreenPrintf("\n");
    }
    fn_80171618(dt);
    if (lbl_804D2FD0 != 0) {
        lbl_804D4F88 -= dt;
        if (lbl_804D4F88 < 0.0f) {
            sndMasterVolume(0x7F, 0xFA, 1, 1);
            sndVolume(0x7F, 0x20, 0xFD);
            sndVolume(0x7F, 0x20, 0xFE);
            lbl_804D2FD0 = 0;
        }
    }
    fn_80173E20();
    return 1;
}

// SoundPopGroup
extern "C" void fn_801701B4(void) {
    if (lbl_804D4F38 > 0) {
        sndPopGroup();
        lbl_804D4F94 -= lbl_804D4F98;
        lbl_804D4F38--;
    } else {
        DebugPrintf("Tried to pop a group, but the sound stack is empty\n");
    }
}

extern "C" int stricmp(const char* a, const char* b);
extern int lbl_804D4F4C;   // number of sound definitions

extern "C" unsigned char __upper_map[256];

// MSL's toupper (ctype inline).
inline int toupper(int c) { return c == -1 ? -1 : (int)__upper_map[(unsigned char)c]; }

extern char** lbl_804D4F40;   // sound group names
extern int lbl_804D4F50;      // number of sound groups
extern void* lbl_804D4F5C;    // sample pool
extern void* lbl_804D4F60;    // project data
extern void* lbl_804D4F64;    // sample directory
extern u8 lbl_80488FA0[0x8000];
void LevelLoadNames(const char* path, int* drive, char* dir, char* name, char* ext);

// SoundPushGroups: loads every sound group whose name starts with prefix from Fear.samp.
static inline void SoundPushGroups(const char* prefix) {
    int len;
    int i;

    lbl_804D4F34 = 0;
    DVDOpen("Fear.samp", &lbl_80488F64);
    lbl_804D4F30 = lbl_80488FA0;
    len = strlen(prefix);
    for (i = 0; i < lbl_804D4F50; i++) {
        if (strncmp(lbl_804D4F40[i], prefix, len) == 0) {
            sndPushGroup(lbl_804D4F60, i, 0, lbl_804D4F64, lbl_804D4F5C);
            lbl_804D4F38++;
        }
    }
    DVDClose(&lbl_80488F64);
    lbl_804D4F98 = lbl_804D4F34;
    lbl_804D4F94 += lbl_804D4F34;
}

// StrUpper: upper-cases in place (the block repeats twice in fn_80171250, the second time on a string literal).
static inline void StrUpper(char* s) {
    int i;

    for (i = 0; s[i] != 0; i++) {
        s[i] = toupper(s[i]);
    }
}

// SoundPushGroup: name is upper-cased in place.
extern "C" void fn_80170214(char* name) {
    StrUpper(name);
    SoundPushGroups(name);
}

typedef int (*FileHandlerFn)(void* data, int size, void* arg);
void FileAddHandler(int type, FileHandlerFn handler, void* arg);
extern "C" int fn_80171D00(void* data, int size, void* arg);


// SoundInit: registers the sound data chunk handler and resets the reverb, fade and filter state.
extern "C" int fn_80170348(void) {
    FileAddHandler(0x2F, fn_80171D00, 0);
    ReverbSetPreset(0);
    sndMasterVolume(0, 0, 1, 1);
    lbl_804D4FD8 = 0;
    lbl_804D2FD0 = 1;
    lbl_804D4FDC = 0;
    lbl_804D4FE0 = 0;
    lbl_804D4FE4 = 0;
    lbl_804D4F88 = 0.0f;
    sndMasterVolume(0, 0, 1, 1);
    fn_8016E768(0.0f, 0);
    fn_8016E910(0, 0x3E80);
    return 1;
}

// FxFind: sound definition index by name, tagged with the top bit; -1 if not found.
int FxFind(const char* name) {
    int i;

    for (i = 0; i < lbl_804D4F4C; i++) {
        if (stricmp(name, lbl_804D4F3C[i]) == 0) {
            return i | 0x80000000;
        }
    }
    return -1;
}

extern OSThread lbl_8046E480;
void GfxFrameSwap(void);
void GfxFrameBegin(void);

// SongStopInline: the body of SongStop (fn_80170EFC), also inlined into LevelUnload.
static inline void SongStopInline(int song) {
    if (song > -1 && song < lbl_804D4F54) {
        if (lbl_804D4F6C[song].seq != -1) {
            sndSeqStop(lbl_804D4F6C[song].seq);
            lbl_804D4F6C[song].seq = -1;
        }
    }
}

// SongsFree: stops and frees every loaded song.
static inline void SongsFree(void) {
    int i;

    for (i = 0; i < lbl_804D4F54; i++) {
        if (lbl_804D4F6C[i].data != 0) {
            if (lbl_804D4F6C[i].seq != -1) {
                SongStopInline(i);
            }
            MemFree(lbl_804D4F6C[i].data, "Msx.cpp", 0xBA7);
            lbl_804D4F6C[i].data = 0;
        }
    }
}

// LevelUnload: frees the level's songs and pops its sound groups.
void LevelUnload(void) {
    int i;

    SongsFree();
    lbl_804D3000 = -1;
    for (i = 0; i < lbl_804D4F38; i++) {
        sndPopGroup();
    }
    lbl_804D4F38 = 0;
    lbl_804D4F94 = 0;
}

// LevelLoaded: pushes the sound groups named after the level.
void LevelLoaded(const char* level) {
    int drive;
    char dir[256];
    char name[256];
    char ext[256];

    LevelLoadNames(level, &drive, dir, name, ext);
    SoundPushGroups(name);
}

// SoundLoadWait: waits for the loader thread, keeping the screen alive.
extern "C" void fn_80170AA4(void) {
    void* result;

    if (lbl_804D4FB4 != 0) {
        while (OSIsThreadTerminated(&lbl_8046E480) == 0) {
            OSYieldThread();
            GfxFrameSwap();
            GfxFrameBegin();
        }
        OSJoinThread(&lbl_8046E480, &result);
        lbl_804D4FB4 = 0;
    }
}

void* FileLoad(const char* path, int* size, int flags);
extern "C" int fn_801738D8(void);
extern "C" int fn_801719BC(void* arg);
extern u8 lbl_8046E798[0x1000];   // the loader thread's stack

// SoundLoad: loads Fear.M3D (the sound definitions), then loads the sound data, on the loader thread when
// useThread is set.
extern "C" void fn_80170B14(int useThread) {
    int size;
    int* header;

    fn_801738D8();
    size = 0;
    header = (int*)FileLoad("Fear.M3D", &size, 0);
    if (header != 0) {
        int* h = size > 0 ? header : 0;
        if (h[0] == 3) {
            bool fits = size - 8 > 0 && h[1] * sizeof(SoundDef) > 0;
            lbl_804D4F68 = fits ? (SoundDef*)(header + 2) : 0;
        }
    }
    if (useThread != 0) {
        lbl_804D4FB4 = 1;
        OSCreateThread(&lbl_8046E480, (void* (*)(void*))fn_801719BC, 0, lbl_8046E798 + sizeof(lbl_8046E798),
                       sizeof(lbl_8046E798), 0x11, 0);
        OSYieldThread();
        OSResumeThread(&lbl_8046E480);
    } else {
        lbl_804D4FB4 = 0;
        fn_801719BC(0);
    }
}

extern "C" double modf(double x, double* ip);

// RoundToInt: rounds half up through modf.
static inline float RoundF(float v) {
    double ip;

    if ((float)modf(v, &ip) >= 0.5f) {
        ip += 1.0;
    }
    return ip;
}

// MusicVolumeGet / EffectsVolumeGet (percent)
extern "C" int fn_80170C30(void) { return RoundF(100.0f * (lbl_804D2FCC / 127.0f)); }

extern "C" int fn_80170CBC(void) { return RoundF(100.0f * (lbl_804D2FC8 / 127.0f)); }

// EffectsVolumeSet / MusicVolumeSet (percent)
extern "C" void fn_80170D48(int percent) { lbl_804D2FC8 = RoundF((127.0f * percent) / 100.0f); }

extern "C" void fn_80170DD4(int percent) { lbl_804D2FCC = RoundF((127.0f * percent) / 100.0f); }


// MusicPause: nested pause/resume of the current song.
extern "C" void fn_80170E60(int pause) {
    if (pause != 0) {
        if (lbl_804D4FFC == 0 && lbl_804D3000 != -1) {
            sndSeqPause(lbl_804D4F6C[lbl_804D3000].seq);
        }
        lbl_804D4FFC++;
    } else {
        if (--lbl_804D4FFC < 1) {
            if (lbl_804D3000 != -1) {
                sndSeqContinue(lbl_804D4F6C[lbl_804D3000].seq);
            }
            lbl_804D4FFC = 0;
        }
    }
}

// SongStop
extern "C" void fn_80170EFC(int song) { SongStopInline(song); }

// A queued song change (0x10 bytes).
struct SongRequest {
    int song;      // 0x00
    int fadeOut;   // 0x04: crossfade time of the playing song
    int fadeIn;    // 0x08: fade time of this song
    int volume;    // 0x0C
};

extern SongRequest lbl_80490FA0[8];   // song request ring
extern int lbl_804D4FE8;   // ring write index
extern int lbl_804D4FEC;   // ring read index
extern int lbl_804D4FF0;   // a crossfade is running
extern int lbl_804D4FF4;   // a new song is starting
extern int lbl_804D4FF8;   // song being faded out
extern int lbl_804D2FFC;   // free ring entries
extern int lbl_804D4F7C;   // show the song overlay

void DebugPrintf(const char* fmt, ...);
extern char** lbl_804D4F44;   // song names

// SongQAdd: queues a song change for SongUpdate (volume 0 means full). A pause still pending is cancelled first.
static inline void SongQAdd(int song, int fadeOut, int fadeIn, int volume) {
    if (lbl_804D4FFC != 0) {
        lbl_804D4FFC = 0;
        if (lbl_804D3000 != -1) {
            sndSeqStop(lbl_804D3000);
            lbl_804D4F6C[lbl_804D3000].seq = -1;
        }
        lbl_804D4FE8 = 0;
        lbl_804D4FEC = 0;
        lbl_804D4FF0 = 0;
        lbl_804D4FF4 = 0;
    }
    int level = volume;
    if (volume == 0) {
        level = 0x7F;
    }
    if (song > -1 && song < lbl_804D4F54) {
        if (lbl_804D4F6C[song].data != 0) {
            if (lbl_804D2FFC != 0) {
                lbl_80490FA0[lbl_804D4FE8].song = song;
                lbl_80490FA0[lbl_804D4FE8].fadeOut = fadeOut;
                lbl_80490FA0[lbl_804D4FE8].fadeIn = fadeIn;
                lbl_80490FA0[lbl_804D4FE8++].volume = level;
                lbl_804D2FFC--;
                lbl_804D4FE8 &= 7;
            } else {
                DebugPrintf("SongQAdd '%s' failed, queue is full\n", lbl_804D4F44[song]);
            }
        } else {
            DebugPrintf("Song '%s' is missing\n", lbl_804D4F44[song]);
        }
    } else {
        DebugPrintf("Invalid song id %d passed to SongQAdd\n", song);
    }
}

// SongCrossfade: queues a song with a crossfade.
extern "C" void fn_80170F64(int song, int fadeOut, int fadeIn, int volume) { SongQAdd(song, fadeOut, fadeIn, volume); }

// SongPlay: queues a song to start.
extern "C" void fn_801710E4(int song, int volume) { SongQAdd(song, 0, 0, volume); }

void* FileLoad(const char* path, int* size, int flags);
extern "C" int sprintf(char* dst, const char* fmt, ...);
extern char** lbl_804D4F44;   // song names
extern char** lbl_804D4F48;   // pairs of song name and group name
extern int lbl_804D4F58;      // number of entries in the pair table

static inline int SongFind(const char* name) {
    int i;

    for (i = 0; i < lbl_804D4F54; i++) {
        if (stricmp(lbl_804D4F44[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static inline int GroupFind(const char* name) {
    int i;

    for (i = 0; i < lbl_804D4F50; i++) {
        if (stricmp(lbl_804D4F40[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

// SongGroupFind: the group listed for a song (the name is upper-cased first).
static inline int SongGroupFind(char* name) {
    int i;

    StrUpper(name);
    for (i = 0; i < lbl_804D4F58; i += 2) {
        if (stricmp(lbl_804D4F48[i], name) == 0) {
            return GroupFind(lbl_804D4F48[i + 1]);
        }
    }
    return -1;
}

// SongLoad: loads a song file and pushes its sound group; returns the song index or -1.
extern "C" int fn_80171250(char* name) {
    int song;
    char path[0x400];
    int size;

    StrUpper(name);
    song = SongFind(name);
    if (song > -1) {
        sprintf(path, "/Songs/%s.song", name);
        lbl_804D4F6C[song].data = FileLoad(path, &size, 0);
        if (lbl_804D4F6C[song].data != 0) {
            lbl_804D4F6C[song].group = SongGroupFind(name);
            if (lbl_804D4F6C[song].group == -1) {
                lbl_804D4F6C[song].group = SongGroupFind("DEFAULT");
            }
            if (lbl_804D4F6C[song].group != -1) {
                SoundPushGroups(lbl_804D4F40[lbl_804D4F6C[song].group]);
            }
            return song;
        }
    }
    return -1;
}

int FileReadSync(void* file, void* dst, int size, int offset);
extern "C" int fn_8000786C(void* file, void* dst, int size, int offset);

// SongUpdate: tracks the running song and crossfade, starts the next queued song, and draws the song overlay.
extern "C" void fn_80171618(float dt) {
    if (lbl_804D4FF0 != 0) {
        if (sndSeqCrossFadeDone(&lbl_804D4F6C[lbl_804D3000].seq)) {
            lbl_804D4FF0 = 0;
        }
    } else if (lbl_804D4FF4 != 0) {
        if (sndSeqGetValid(lbl_804D4F6C[lbl_804D3000].seq)) {
            lbl_804D4FF4 = 0;
        }
    } else if (lbl_804D3000 != -1 && !sndSeqGetValid(lbl_804D4F6C[lbl_804D3000].seq)) {
        lbl_804D3000 = -1;
    }
    if (lbl_804D4FF0 == 0 && lbl_804D4FF4 == 0 && lbl_804D4FFC == 0 && lbl_804D4FE8 != lbl_804D4FEC) {
        SongRequest* req = &lbl_80490FA0[lbl_804D4FEC++];

        lbl_804D2FFC++;
        lbl_804D4FEC &= 7;
        if (lbl_804D3000 == -1) {
            int volume;
            int song;

            song = req->song;
            volume = req->volume;

            lbl_804D4F6C[song].seq =
                sndSeqPlayEx(lbl_804D4F6C[song].group, song, lbl_804D4F6C[song].data, 0, 1);
            sndSeqVolume(volume, 0, lbl_804D4F6C[song].seq, 0);
            lbl_804D3000 = song;
            lbl_804D4FF0 = 0;
            lbl_804D4FF4 = 1;
        } else {
            int song = req->song;

            if (lbl_804D3000 != song) {
                SND_CROSSFADE fade;

                fade.seqId1 = lbl_804D4F6C[lbl_804D3000].seq;
                fade.time1 = req->fadeOut;
                fade.seqId2 = -1;
                fade.time2 = req->fadeIn;
                fade.arr2 = lbl_804D4F6C[song].data;
                fade.gid2 = lbl_804D4F6C[song].group;
                fade.sid2 = song;
                fade.vol2 = req->volume;
                fade.studio2 = 1;
                fade.trackMute2[1] = 0;
                fade.trackMute2[0] = 0;
                fade.speed2 = 0;
                fade.flags = SND_CROSSFADE_SYNC;
                lbl_804D4F6C[lbl_804D3000].seq = -1;
                sndSeqCrossFade(&fade, &lbl_804D4F6C[song].seq);
                lbl_804D4FF0 = 1;
                lbl_804D4FF8 = lbl_804D3000;
                lbl_804D3000 = song;
            } else {
                DebugPrintf("Attempted to xfade same song to itself (%s)\n", lbl_804D4F44[song]);
            }
        }
    }
    if (lbl_804D4F7C != 0) {
        int i;

        if (lbl_804D3000 != -1) {
            if (lbl_804D4FF4 == 1) {
                ScreenPrintf("Starting: %s\n", lbl_804D4F44[lbl_804D3000]);
            } else if (lbl_804D4FF0 == 0) {
                ScreenPrintf("Playing: %s\n", lbl_804D4F44[lbl_804D3000]);
            } else {
                ScreenPrintf("XFading: %s->%s\n", lbl_804D4F44[lbl_804D4FF8], lbl_804D4F44[lbl_804D3000]);
            }
        } else {
            ScreenPrintf("Playing: <nothing>\n");
        }
        ScreenPrintf("Queued:\n");
        for (i = lbl_804D4FEC; i != lbl_804D4FE8; i = (i + 1) & 7) {
            ScreenPrintf("    %s [%d, %d]\n", lbl_804D4F44[lbl_80490FA0[i].song], lbl_80490FA0[i].fadeOut,
                         lbl_80490FA0[i].fadeIn);
        }
    }
}

extern "C" void* fn_80173D5C(u32 offset, u32 size);
extern "C" void fn_80174FD0(void* p);
extern "C" void* fn_80175000(size_t size);
extern "C" void fn_801740EC(void);

// SoundSystemInit: allocates the slot table, starts MusyX with the game's heap, sets up the studios and loads the
// common sound groups.
extern "C" int fn_801719BC(void* arg) {
    SND_HOOKS hooks = {fn_80175000, fn_80174FD0};
    int i;

    lbl_804D4FBC = (SoundSlot*)MemAlloc(0x100 * sizeof(SoundSlot), "Msx.cpp", 0x136);
    for (i = 0; i < 0x100; i++) {
        lbl_804D4FBC[i].kind = 0;
        lbl_804D4FBC[i].gen = 1;
    }
    AIInit(0);
    sndSetHooks(&hooks);
    sndInit(0x40, 0x20, 0x20, 3, 1, 0x880000);
    sndActivateStudioEx(1, 0, SND_STUDIO_TYPE_STD);
    sndAddStudioInput(0, &lbl_804D2FEC);
    sndActivateStudioEx(2, 0, SND_STUDIO_TYPE_STD);
    sndAddStudioInput(0, &lbl_804D2FF0);
    fn_801740EC();
    sndVolume(0x7F, 0, 0xFF);
    sndVolume(0x7F, 0x20, 0xFD);
    sndVolume(0x7F, 0x20, 0xFE);
    sndMasterVolume(0, 0, 1, 1);
    fn_8016E6D8(OSGetSoundMode());
    sndSetSampleDataUploadCallback(fn_80173D5C, 0x8000);
    lbl_804D3000 = -1;
    lbl_804D4FE8 = 0;
    lbl_804D4FEC = 0;
    lbl_804D4FF0 = 0;
    SoundPushGroups("COMMON");
    lbl_804D4F38 = 0;
    lbl_804D4F90 = lbl_804D4F94;
    lbl_804D4F94 = 0;
    lbl_804D4F98 = 0;
    return 0;
}

// Header of the sound data chunk (0x14 bytes): the arrays and the string table follow it.
struct SoundDataHeader {
    int version;      // 0x00
    int numIds;       // 0x04
    int numReverbs;   // 0x08
    int stringSize;   // 0x0C
    int pad10;
};

extern char** lbl_804D4F3C;   // sound names, by definition index
extern int lbl_804D4F4C;      // number of sound definitions

static inline int SoundNameFind(const char* name) {
    int i;

    for (i = 0; i < lbl_804D4F4C; i++) {
        if (stricmp(lbl_804D4F3C[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static inline u32 ReverbNameFind(const char* name) {
    u32 i;

    for (i = 0; i < 17; i++) {
        if (stricmp(lbl_803A7CA8[i], name) == 0) {
            return i;
        }
    }
    DebugPrintf("Reverb mode \"%s\" not found\n", name);
    return 0;
}

// SoundDataHandler: the chunk handler for the built sound data; resolves the names it refers to.
extern "C" int fn_80171D00(void* data, int size, void* arg) {
    u8* p = (u8*)data;
    SoundDataHeader* header = size > 0 ? (SoundDataHeader*)p : 0;
    int left = size - sizeof(SoundDataHeader);
    p += sizeof(SoundDataHeader);

    if (header->version == 2) {
        bool ok;
        char* strings;
        int i;

        lbl_804D4FE0 = header->numIds;
        ok = left > 0 && lbl_804D4FE0 * sizeof(SoundId) != 0;
        lbl_804D4FD8 = ok ? (SoundId*)p : 0;
        p += lbl_804D4FE0 * sizeof(SoundId);
        left -= lbl_804D4FE0 * sizeof(SoundId);
        lbl_804D4FE4 = header->numReverbs;
        ok = left > 0 && lbl_804D4FE4 * sizeof(SoundReverb) != 0;
        lbl_804D4FDC = ok ? (SoundReverb*)p : 0;
        p += lbl_804D4FE4 * sizeof(SoundReverb);
        left -= lbl_804D4FE4 * sizeof(SoundReverb);
        ok = left > 0 && header->stringSize > 0;
        strings = ok ? (char*)p : 0;
        for (i = 0; i < lbl_804D4FE0; i++) {
            lbl_804D4FD8[i].name = strings + (int)lbl_804D4FD8[i].name;
            lbl_804D4FD8[i].fx = SoundNameFind(lbl_804D4FD8[i].name);
        }
        for (i = 0; i < lbl_804D4FE4; i++) {
            lbl_804D4FDC[i].preset = (int)(strings + lbl_804D4FDC[i].preset);
            lbl_804D4FDC[i].preset = ReverbNameFind((const char*)lbl_804D4FDC[i].preset);
        }
    } else {
        DebugPrintf("MSX version mis-match (expected %d, got %d)\n", 2, header->version);
    }
    return 1;
}

extern int lbl_804D2FF4;   // reverb zones enabled

// ReverbUpdateZone: applies the preset of the first reverb box holding pos (preset 0 outside them all).
extern "C" void fn_80171F40(int* pos) {
    int i;

    if (lbl_804D2FF4 != 0) {
        for (i = 0; i < lbl_804D4FE4; i++) {
            SoundReverb* zone = &lbl_804D4FDC[i];

            if ((((pos[0] - zone->min[0]) | (pos[1] - zone->min[1]) | (pos[2] - zone->min[2]) |
                  (zone->max[0] - pos[0]) | (zone->max[1] - pos[1]) | (zone->max[2] - pos[2])) >>
                 31) == 0) {
                ReverbSetPreset(lbl_804D4FDC[i].preset);
                return;
            }
        }
        ReverbSetPreset(0);
    }
}

// The camera returned by fn_800C6448 (forward vector at 0x0C, position at 0x24).
struct DebugCamera {
    u8 pad0[0x0C];
    Vec3 forward;
    u8 pad18[0x24 - 0x18];
    Vec3 pos;
};

extern "C" DebugCamera* fn_800C6448(void);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800092CC(void);
extern "C" int fn_80010330(int id, int a);
extern "C" int fn_80010448(int id, int a);
extern "C" void fn_80172660(SoundReverb* zone);
void TextSetSize(int size);
void TextSetColor(int r, int g, int b, int a);
void GfxSetVtxDesc(int mode);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
void WorldToScreen(Vec3* out, Vec3* in);
void DebugTextPos(int x, int y, int mode);
void DebugText(const char* format, ...);

// ReverbZonesDraw: labels and boxes the reverb zones in front of the camera.
extern "C" void fn_801723B8(void) {
    DebugCamera* camera;
    int i;

    if (lbl_804D4FE4 != 0) {
        TextSetSize(12);
        TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
        camera = fn_800C6448();
        fn_800092CC();
        GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_FALSE);
        GXSetLineWidth(0x18, GX_TO_ONE);
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        switch (fn_80010448(-4, 1)) {
        case 2:
            fn_80010330(-4, 1);
            break;
        case 0:
        case 8:
            fn_80010448(-4, 1);
            break;
        }
        GfxSetCullMode(GX_CULL_NONE);
        for (i = 0; i < lbl_804D4FE4; i++) {
            SoundReverb* zone = &lbl_804D4FDC[i];
            Vec3 dir;

            dir.x = zone->min[0] - camera->pos.x;
            dir.y = zone->min[1] - camera->pos.y;
            dir.z = zone->min[2] - camera->pos.z;
            if (fn_800E1020(&dir) < 18000.0f &&
                dir.x * camera->forward.x + dir.y * camera->forward.y + dir.z * camera->forward.z > 0.0f) {
                Vec3 screen;

                screen.x = zone->min[0];
                screen.y = zone->min[1];
                screen.z = zone->min[2];
                WorldToScreen(&screen, &screen);
                DebugTextPos(screen.x, screen.y, 2);
                DebugText("Reverb %s", lbl_803A7CA8[zone->preset]);
            }
            fn_80172660(zone);
        }
    }
}

// One vertex of the box below, with both texture coordinates at 0.
static inline void ReverbZoneVertex(float x, float y, float z, u8 r, u8 g, u8 b) {
    GXPosition3f32(x, y, z);
    GXColor4u8(r, g, b, 0xFF);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
}

// ReverbZoneDraw: draws the edges of a reverb zone's box and then its faces in a darker colour.
// Retail reads the max corner one word too far (+0x14..+0x1C, so its z is the next zone's preset): the entries are
// 0x1C bytes and fn_80171F40 tests the corner at +0x10..+0x18.
extern "C" void fn_80172660(SoundReverb* zone) {
    GXBegin(GX_LINESTRIP, GX_VTXFMT2, 10);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->max[3], 0x80, 0x80, 0x40);

    GXBegin(GX_LINES, GX_VTXFMT2, 6);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->max[3], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->min[2], 0x80, 0x80, 0x40);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->max[3], 0x80, 0x80, 0x40);

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 10);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->max[3], 0x20, 0x20, 8);

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 4);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->min[2], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->min[2], 0x20, 0x20, 8);

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 4);
    ReverbZoneVertex(zone->min[0], zone->min[1], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->min[0], zone->max[2], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->min[1], zone->max[3], 0x20, 0x20, 8);
    ReverbZoneVertex(zone->max[1], zone->max[2], zone->max[3], 0x20, 0x20, 8);
}

// Header of the sound table file Fear.MMF (0x40 bytes). The four name tables, the string table and the MusyX
// pool, project and sample directory follow it, each rounded up.
struct SoundTableHeader {
    int version;       // 0x00
    int numSounds;     // 0x04
    int numGroups;     // 0x08
    int numSongs;      // 0x0C
    int numPairs;      // 0x10
    int stringSize;    // 0x14
    int poolSize;      // 0x18
    int projSize;      // 0x1C
    int sampdirSize;   // 0x20
    u8 pad24[0x40 - 0x24];
};

// ChunkTake: points `out` at the next `size` bytes of the chunk (0 when they are not there). The block repeats
// once per array.
template <class T>
static inline void ChunkTake(T*& out, u8*& data, int& left, int size) {
    bool ok = left > 0 && size > 0;

    out = (T*)(ok ? data : 0);
    data += size;
    left -= size;
}

// SoundTableLoad: loads Fear.MMF, points the name tables into it and allocates the song table.
extern "C" int fn_801738D8(void) {
    int size = 0;
    u8* data = (u8*)FileLoad("Fear.MMF", &size, 0);

    if (data != 0) {
        SoundTableHeader* header = size > 0 ? (SoundTableHeader*)data : 0;
        int left = size - sizeof(SoundTableHeader);

        data += sizeof(SoundTableHeader);
        if (header->version == 3) {
            char* strings;
            int i;
            int j;

            ChunkTake(lbl_804D4F3C, data, left, ((header->numSounds + 7) & ~7) * sizeof(char*));
            ChunkTake(lbl_804D4F40, data, left, ((header->numGroups + 7) & ~7) * sizeof(char*));
            ChunkTake(lbl_804D4F44, data, left, ((header->numSongs + 7) & ~7) * sizeof(char*));
            ChunkTake(lbl_804D4F48, data, left, ((header->numPairs + 7) & ~7) * sizeof(char*));
            ChunkTake(strings, data, left, OSRoundUp32B(header->stringSize));
            ChunkTake(lbl_804D4F5C, data, left, OSRoundUp32B(header->poolSize));
            ChunkTake(lbl_804D4F60, data, left, OSRoundUp32B(header->projSize));
            ChunkTake(lbl_804D4F64, data, left, (header->sampdirSize + 7) & ~7);
            lbl_804D4F4C = header->numSounds;
            for (i = 0; i < lbl_804D4F4C; i++) {
                lbl_804D4F3C[i] = strings + (int)lbl_804D4F3C[i];
            }
            lbl_804D4F50 = header->numGroups;
            for (i = 0; i < lbl_804D4F50; i++) {
                lbl_804D4F40[i] = strings + (int)lbl_804D4F40[i];
                for (j = 0; lbl_804D4F40[i][j] != 0; j++) {
                    lbl_804D4F40[i][j] = toupper(lbl_804D4F40[i][j]);
                }
            }
            lbl_804D4F54 = header->numSongs;
            for (i = 0; i < lbl_804D4F54; i++) {
                lbl_804D4F44[i] = strings + (int)lbl_804D4F44[i];
                for (j = 0; lbl_804D4F44[i][j] != 0; j++) {
                    lbl_804D4F44[i][j] = toupper(lbl_804D4F44[i][j]);
                }
            }
            lbl_804D4F58 = header->numPairs;
            for (i = 0; i < lbl_804D4F58; i++) {
                lbl_804D4F48[i] = strings + (int)lbl_804D4F48[i];
                for (j = 0; lbl_804D4F48[i][j] != 0; j++) {
                    lbl_804D4F48[i][j] = toupper(lbl_804D4F48[i][j]);
                }
            }
            lbl_804D4F6C = (Song*)MemAlloc(lbl_804D4F54 * sizeof(Song), "Msx.cpp", 0x8A3);
            for (i = 0; i < lbl_804D4F54; i++) {
                lbl_804D4F6C[i].data = 0;
                lbl_804D4F6C[i].seq = -1;
            }
            return 1;
        }
    }
    return 0;
}

// SoundDataRead: reads the next chunk of the sound data file (async while the loader thread runs).
extern "C" void* fn_80173D5C(u32 offset, u32 size) {
    if (lbl_804D4FB4 == 0) {
        FileReadSync(&lbl_80488F64, lbl_804D4F30, size, offset);
    } else {
        fn_8000786C(&lbl_80488F64, lbl_804D4F30, size, offset);
    }
    lbl_804D4F34 += size;
    return lbl_804D4F30;
}

// MemFreeCallback / MemAllocCallback: the memory hooks handed out through the hook table in .sdata2.
extern "C" void fn_80174FD0(void* p) { MemFree(p, "Msx.cpp", 0x41A); }

extern "C" void* fn_80175000(size_t size) { return MemAlloc(size, "Msx.cpp", 0x413); }

// Functions not drafted yet (symbol names are still the placeholders):
// TODO (not drafted yet, 0x2C bytes at 0x8016E578): fn_8016E578
// TODO (not drafted yet, 0x134 bytes at 0x8016E5A4): fn_8016E5A4
extern float lbl_80488910[2][SND_AUX_BLOCKSIZE];   // reverb work buffers (left, right)


extern "C" int fn_80170C28(void) { return 1; }

extern "C" int fn_8016F4DC(int pause, int group);

// SoundResumeGroup / SoundPauseGroup
extern "C" void fn_80173DD0(int group) { fn_8016F4DC(0, group); }

extern "C" void fn_80173DF8(int group) { fn_8016F4DC(1, group); }

extern "C" void fn_80174380(u8 reason, SND_AUX_INFO* info, void* user);
extern int lbl_804D4FC4;   // preset selected outside the reverb zones
extern int lbl_804D4FD0;   // reverb callback installed
extern int lbl_804D4FD4;   // reverb wanted
extern int lbl_804D2FF8;

// ReverbUpdate: applies the selected preset (when zones are off) and installs or removes the aux callback.
extern "C" void fn_80173E20(void) {
    if (lbl_804D2FF4 == 0) {
        if (lbl_804D4FC4 != lbl_804D4FC8) {
            ReverbSetPreset(lbl_804D4FC4);
        }
    } else {
        lbl_804D4FC4 = lbl_804D4FC8;
    }
    if (lbl_804D4FD0 != lbl_804D4FD4) {
        lbl_804D4FD0 = lbl_804D4FD4;
        if (lbl_804D4FD4 != 0) {
            sndSetAuxProcessingCallbacks(2, fn_80174380, &lbl_8046F8FC, 0xFF, 0, 0, 0, 0xFF, 0);
            lbl_804D2FF8 = 1;
        } else {
            sndSetAuxProcessingCallbacks(2, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0);
            lbl_804D2FF8 = 0;
        }
    }
}

// Settings of the standard (MusyX) reverb on studio 1 (0x803A80E8; the output mode names follow it).
struct StdReverbSettings {
    int unk0;
    float time;
    float preDelay;
    float damping;
    float coloration;
    float mix;
};

extern StdReverbSettings lbl_803A80E8;
extern SND_AUX_REVERBSTD lbl_80488E10;

// ReverbInit: MusyX reverb on studio 1, Freeverb (preset 0, mono) on studio 2.
extern "C" void fn_801740EC(void) {
    lbl_80488E10.tempDisableFX = 0;
    lbl_80488E10.time = lbl_803A80E8.time;
    lbl_80488E10.preDelay = lbl_803A80E8.preDelay;
    lbl_80488E10.damping = lbl_803A80E8.damping;
    lbl_80488E10.coloration = lbl_803A80E8.coloration;
    lbl_80488E10.mix = lbl_803A80E8.mix;
    sndAuxCallbackPrepareReverbSTD(&lbl_80488E10);
    sndSetAuxProcessingCallbacks(1, sndAuxCallbackReverbSTD, &lbl_80488E10, 0xFF, 0, 0, 0, 0xFF, 0);
    lbl_804D4FC8 = 0;
    lbl_804D4FCC = 0;
    {
        ReverbPreset* p = lbl_803A7CEC[0];

        lbl_8046F8E8 = *p;
        lbl_8046F8FC.setroomsize(p->room);
        lbl_8046F8FC.setdamp(p->damp);
        lbl_8046F8FC.setwet(p->wet);
        lbl_8046F8FC.setdry(p->dry);
        lbl_8046F8FC.setwidth(p->width);
        lbl_8046F8FC.update();
    }
    lbl_804D4FD4 = 1;
    lbl_804D4FD0 = 1;
    sndSetAuxProcessingCallbacks(2, fn_80174380, &lbl_8046F8FC, 0xFF, 0, 0, 0, 0xFF, 0);
    lbl_804D2FF8 = 1;
}

// ReverbAuxCallback: runs one MusyX aux block through the Freeverb model (user is the revmodel).
extern "C" void fn_80174380(u8 reason, SND_AUX_INFO* info, void* user) {
    int i;

    if (reason == SND_AUX_REASON_BUFFERUPDATE) {
        for (i = 0; i < SND_AUX_BLOCKSIZE; i++) {
            lbl_80488910[0][i] = info->data.bufferUpdate.left[i] / 16777215.0;
            lbl_80488910[1][i] = info->data.bufferUpdate.right[i] / 16777215.0;
        }
        ((revmodel*)user)->processreplace(lbl_80488910[0], lbl_80488910[1], lbl_80488910[0], lbl_80488910[1],
                                          SND_AUX_BLOCKSIZE, 1);
        for (i = 0; i < SND_AUX_BLOCKSIZE; i++) {
            info->data.bufferUpdate.left[i] = (s32)(16777215.0 * lbl_80488910[0][i]);
            info->data.bufferUpdate.right[i] = (s32)(16777215.0 * lbl_80488910[1][i]);
        }
    }
}

void revmodel::processreplace(float* inputL, float* inputR, float* outputL, float* outputR, long numsamples,
                              int skip) {
    float outL, outR, input;
    int i;

    while (numsamples-- > 0) {
        outL = outR = 0;
        input = (*inputL + *inputR) * gain;
        // Accumulate comb filters in parallel
        for (i = 0; i < numcombs; i++) {
            outL += combL[i].process(input);
            outR += combR[i].process(input);
        }
        // Feed through allpasses in series
        for (i = 0; i < numallpasses; i++) {
            outL = allpassL[i].process(outL);
            outR = allpassR[i].process(outR);
        }
        // Calculate output REPLACING anything already there
        *outputL = outL * wet1 + outR * wet2 + *inputL * dry;
        *outputR = outR * wet1 + outL * wet2 + *inputR * dry;
        // Increment sample pointers, allowing for interleave (if any)
        inputL += skip;
        inputR += skip;
        outputL += skip;
        outputR += skip;
    }
}

revmodel::revmodel() {
    // Tie the components to their buffers
    combL[0].setbuffer(bufcombL1, combtuningL1);
    combR[0].setbuffer(bufcombR1, combtuningR1);
    combL[1].setbuffer(bufcombL2, combtuningL2);
    combR[1].setbuffer(bufcombR2, combtuningR2);
    combL[2].setbuffer(bufcombL3, combtuningL3);
    combR[2].setbuffer(bufcombR3, combtuningR3);
    combL[3].setbuffer(bufcombL4, combtuningL4);
    combR[3].setbuffer(bufcombR4, combtuningR4);
    combL[4].setbuffer(bufcombL5, combtuningL5);
    combR[4].setbuffer(bufcombR5, combtuningR5);
    combL[5].setbuffer(bufcombL6, combtuningL6);
    combR[5].setbuffer(bufcombR6, combtuningR6);
    combL[6].setbuffer(bufcombL7, combtuningL7);
    combR[6].setbuffer(bufcombR7, combtuningR7);
    combL[7].setbuffer(bufcombL8, combtuningL8);
    combR[7].setbuffer(bufcombR8, combtuningR8);
    allpassL[0].setbuffer(bufallpassL1, allpasstuningL1);
    allpassR[0].setbuffer(bufallpassR1, allpasstuningR1);
    allpassL[1].setbuffer(bufallpassL2, allpasstuningL2);
    allpassR[1].setbuffer(bufallpassR2, allpasstuningR2);
    allpassL[2].setbuffer(bufallpassL3, allpasstuningL3);
    allpassR[2].setbuffer(bufallpassR3, allpasstuningR3);
    allpassL[3].setbuffer(bufallpassL4, allpasstuningL4);
    allpassR[3].setbuffer(bufallpassR4, allpasstuningR4);

    // Set default values
    allpassL[0].setfeedback(0.5f);
    allpassR[0].setfeedback(0.5f);
    allpassL[1].setfeedback(0.5f);
    allpassR[1].setfeedback(0.5f);
    allpassL[2].setfeedback(0.5f);
    allpassR[2].setfeedback(0.5f);
    allpassL[3].setfeedback(0.5f);
    allpassR[3].setfeedback(0.5f);
    setwet(initialwet);
    setroomsize(initialroom);
    setdry(initialdry);
    setdamp(initialdamp);
    setwidth(initialwidth);
    setmode(initialmode);

    // Buffer will be full of rubbish - so we MUST mute them
    mute();
}

comb::comb() {
    filterstore = 0;
    bufidx = 0;
    feedback = 0;
    damp1 = 0;
    damp2 = 1;
    buffer = 0;
    bufsize = 0;
}

allpass::allpass() {
    bufidx = 0;
    feedback = 0;
    buffer = 0;
    bufsize = 0;
}

// Takes the first free slot and advances its generation (1..15); -1 when all are used.
static inline int SoundSlotAlloc() {
    int i;
    for (i = 0; i < 0x100; i++) {
        if (lbl_804D4FBC[i].kind == 0) {
            lbl_804D4FBC[i].kind = 1;
            lbl_804D4FBC[i].gen++;
            if (lbl_804D4FBC[i].gen > 0xF) {
                lbl_804D4FBC[i].gen = 1;
            }
            return i;
        }
    }
    return -1;
}

extern int lbl_804D4FAC;   // skip positional sounds that start out of range

// 0x80175030: starts sound `fx` (positional when pos is given) in slot `handle`, or in a new slot when it is
// -1. Returns the slot handle, or -1 when it cannot play (onStop then runs at once).
extern "C" int fn_80175030(int fx, int* pos, void (*onStop)(void*), void* arg, int handle) {
    int id;
    SoundDef* def;
    int paused = 0;

    if (lbl_804D4F68 == 0) {
        return -1;
    }
    if (pos != 0 && lbl_804D4FAC != 0) {
        Vec3 p;
        int dist;
        fn_80175A90(&p, pos, &dist);
        if (dist < lbl_804D4F68[fx].range) {
            pos = 0;
        } else {
            return -1;
        }
    }
    id = fx & 0x7FFFFFFF;
    def = &lbl_804D4F68[id];
    if (lbl_804D4FA0 & (1 << def->group)) {
        if (!(def->flags & 1)) {
            if (onStop != 0) {
                onStop(arg);
            }
            return -1;
        }
        paused = 1;
    }
    if (handle == -1) {
        handle = SoundSlotAlloc();
        if (handle == -1) {
            if (onStop != 0) {
                onStop(arg);
            }
            DebugPrintf("Out of sound play info space\n");
            return -1;
        }
    }
    lbl_804D4FBC[handle].onStop = onStop;
    lbl_804D4FBC[handle].stopArg = arg;
    lbl_804D4FBC[handle].def = id;
    if (pos != 0) {
        static u16 sEmitterId = 0;
        Vec3 p;
        SND_FVECTOR dir = {0.0f, 0.0f, 0.0f};
        u32 flags = 0x101;

        if (lbl_804D2FD8 != 0) {
            flags |= 0x80;
        }
        int* dst = lbl_804D4FBC[handle].pos;
        dst[0] = pos[0];
        dst[1] = pos[1];
        dst[2] = pos[2];
        fn_80175A90(&p, pos, &lbl_804D4FBC[handle].dist);
        memset(&lbl_804D4FBC[handle].emitter, 0, sizeof(SND_EMITTER));
        lbl_804D4FBC[handle].music = 0;
        lbl_804D4FBC[handle].volume = def->baseVolume;
        if (def->flags & 1) {
            flags |= 6;
        } else {
            flags |= 0x20;
            if (lbl_804D4FBC[handle].dist > def->range) {
                if (onStop != 0) {
                    onStop(arg);
                }
                lbl_804D4FBC[handle].kind = 0;
                if (lbl_804D4F70 != 0) {
                    DebugPrintf("Play3d %d (%s) %d %d %d (%d) - out of range\n", id, lbl_804D4F3C[id], pos[0],
                                pos[1], pos[2], lbl_804D4FBC[handle].dist);
                }
                return -1;
            }
        }
        lbl_804D4FBC[handle].params.paraArray = lbl_804D4FBC[handle].paraBuf;
        SND_PARAMETER_INFO* info = &lbl_804D4FBC[handle].params;
        info->numPara = 2;
        info->paraArray[0].ctrl = 0x5B;
        info->paraArray[0].paraData.value7 = def->reverb;
        info->paraArray[1].ctrl = 0x80;
        info->paraArray[1].paraData.value14 = lbl_804D2FE4;
        if (lbl_804D4FA4 != 0 && def->reverb > 0) {
            sndFXAddFilterSetting2ParameterInfo(info, 1, lbl_804D2FD4);
        }
        if ((def->flags & 1) && lbl_804D4FBC[handle].dist > def->range + 5000) {
            lbl_804D4FBC[handle].kind = 3;
            if (lbl_804D4F70 != 0) {
                DebugPrintf("Play3d %d (%s) %d %d %d (%d) - env out of range, marking as OOR\n", id,
                            lbl_804D4F3C[id], pos[0], pos[1], pos[2], lbl_804D4FBC[handle].dist);
            }
        } else if (paused != 0) {
            lbl_804D4FBC[handle].kind = 2;
        } else {
            lbl_804D4FBC[handle].kind = 1;
            if (def->reverb != 0) {
                lbl_804D4FBC[handle].voice = sndAddEmitter2StudioParaEx(
                    &lbl_804D4FBC[handle].emitter, (SND_FVECTOR*)&p, &dir, def->range, def->comp, flags, id,
                    sEmitterId, def->baseVolume, def->minVolume, 2, &lbl_804D4FBC[handle].params);
            } else {
                lbl_804D4FBC[handle].voice = sndAddEmitter2StudioEx(
                    &lbl_804D4FBC[handle].emitter, (SND_FVECTOR*)&p, &dir, def->range, def->comp, flags, id,
                    sEmitterId, def->baseVolume, def->minVolume, 2);
            }
            sEmitterId++;
            lbl_804D4FBC[handle].delay = 0;
        }
        if (lbl_804D4F70 != 0) {
            DebugPrintf("Play3d %d (%s) %d %d %d (%d)\n", id, lbl_804D4F3C[id], pos[0], pos[1], pos[2],
                        lbl_804D4FBC[handle].dist);
        }
        return handle | (lbl_804D4FBC[handle].gen << 24);
    } else {
        if (lbl_804D4F70 != 0) {
            DebugPrintf("Play2d %d (%s)\n", id, lbl_804D4F3C[id]);
        }
        lbl_804D4FBC[handle].music = 1;
        lbl_804D4FBC[handle].params.paraArray = lbl_804D4FBC[handle].paraBuf;
        SND_PARAMETER_INFO* info = &lbl_804D4FBC[handle].params;
        info->numPara = 2;
        info->paraArray[0].ctrl = 0x5B;
        info->paraArray[0].paraData.value7 = def->reverb;
        info->paraArray[1].ctrl = 0x80;
        info->paraArray[1].paraData.value14 = lbl_804D2FE4;
        if (lbl_804D4FA4 != 0 && def->reverb > 0) {
            sndFXAddFilterSetting2ParameterInfo(info, 1, lbl_804D2FD4);
        }
        if (paused != 0) {
            lbl_804D4FBC[handle].kind = 2;
        } else {
            if (def->reverb != 0) {
                lbl_804D4FBC[handle].voice =
                    sndFXStartParaInfo(id, def->volume, def->pan, 2, &lbl_804D4FBC[handle].params);
            } else {
                lbl_804D4FBC[handle].voice = sndFXStartEx(id, def->volume, def->pan, 2);
            }
            lbl_804D4FBC[handle].delay = 0;
        }
    }
    return handle | (lbl_804D4FBC[handle].gen << 24);
}

// SoundSlotsUpdate: every few frames re-checks each playing sound: drops the finished ones, updates the emitters
// and parks (kind 3) or restarts the looping ones as the listener moves.
extern "C" void fn_8017575C(int frames) {
    int off;
    int i;

    for (i = 0, off = 0; i < 0x100; i++, off += sizeof(SoundSlot)) {
        SoundSlot* slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
        if (slot->kind == 1) {
            slot->delay -= frames;
            if (((SoundSlot*)((char*)lbl_804D4FBC + off))->delay < 0) {
                ((SoundSlot*)((char*)lbl_804D4FBC + off))->delay = 0;
                slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                if (slot->music == 0) {
                    if (!(lbl_804D4F68[slot->def].flags & 1) && !sndCheckEmitter(&slot->emitter)) {
                        if (lbl_804D4F70 != 0) {
                            slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                            DebugPrintf("SndUpdate %d (%s) %d - ended\n", slot->def, lbl_804D4F3C[slot->def],
                                        slot->dist);
                        }
                        sndRemoveEmitter(&((SoundSlot*)((char*)lbl_804D4FBC + off))->emitter);
                        ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 0;
                        slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                        if (slot->onStop != 0) {
                            slot->onStop(slot->stopArg);
                        }
                    } else {
                        Vec3 p;
                        Vec3 dir = {0.0f, 0.0f, 0.0f};
                        SoundDef* def;

                        slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                        fn_80175A90(&p, slot->pos, &slot->dist);
                        slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                        def = &lbl_804D4F68[slot->def];
                        if ((def->flags & 1) && slot->dist - 5000 > def->range) {
                            if (lbl_804D4F70 != 0) {
                                DebugPrintf("SndUpdate %d (%s) %d - fell out of range\n", slot->def,
                                            lbl_804D4F3C[slot->def], slot->dist);
                            }
                            sndRemoveEmitter(&((SoundSlot*)((char*)lbl_804D4FBC + off))->emitter);
                            ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 3;
                        } else {
                            sndUpdateEmitter(&slot->emitter, (SND_FVECTOR*)&p, (SND_FVECTOR*)&dir, (u8)slot->volume,
                                             0);
                        }
                    }
                } else if (sndFXCheck(slot->voice) == -1) {
                    if (lbl_804D4F70 != 0) {
                        slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                        DebugPrintf("SndUpdate %d (%s) %d - ended\n", slot->def, lbl_804D4F3C[slot->def],
                                    slot->dist);
                    }
                    ((SoundSlot*)((char*)lbl_804D4FBC + off))->kind = 0;
                    slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                    if (slot->onStop != 0) {
                        slot->onStop(slot->stopArg);
                    }
                }
            }
        } else if (slot->kind == 3) {
            Vec3 p;

            fn_80175A90(&p, slot->pos, &slot->dist);
            slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
            if (slot->dist - 4000 < lbl_804D4F68[slot->def].range) {
                if (lbl_804D4F70 != 0) {
                    DebugPrintf("SndUpdate %d (%s) %d - back in range\n", slot->def, lbl_804D4F3C[slot->def],
                                slot->dist);
                }
                slot = (SoundSlot*)((char*)lbl_804D4FBC + off);
                fn_80175030(slot->def, slot->pos, slot->onStop, slot->stopArg, i);
            }
        }
    }
}

extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
extern "C" float __fres(float);
float __fabsf(float x);

// Normalizes src into dst and returns the old length (0 for a near-zero vector). Retail uses the shared asm
// VecNormalizeLen0 (include/game/vecnorm.h); kept in C while the unit does not fully match.
inline float VecNormalizeLen0(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// SoundToListenerSpace: the position relative to the nearest listener, in that listener's frame. Returns the
// listener index and the distance to it.
extern "C" int fn_80175A90(Vec3* out, int* pos, int* distOut) {
    Vec3 d = {0.0f, 0.0f, 0.0f};
    int best;
    int i;
    float x;
    float y;
    float z;
    float nearest;
    float dist;

    x = pos[0];
    y = pos[1];
    z = pos[2];
    best = 0;
    d.x = x - ((PlaceF*)&gListenerMatrices[0])->pos.x;
    d.y = y - ((PlaceF*)&gListenerMatrices[0])->pos.y;
    d.z = z - ((PlaceF*)&gListenerMatrices[0])->pos.z;
    nearest = d.x * d.x + d.y * d.y + d.z * d.z;
    for (i = 1; i < lbl_804D4FB8; i++) {
        const Vec3* lp = &((PlaceF*)&gListenerMatrices[i])->pos;
        float dx = x - lp->x;
        float dy = y - lp->y;
        float dz = z - lp->z;

        float lenSq = dx * dx + dy * dy + dz * dz;

        dist = lenSq;
        if (lenSq < nearest) {
            nearest = lenSq;
            d.x = dx;
            best = i;
            d.y = dy;
            d.z = dz;
        }
    }
    if (nearest != 0.0f) {
        dist = VecNormalizeLen0(&d, &d);
        fn_800A0030(&d, &gListenerMatrices[best], &d);
        out->x = d.x * dist;
        out->y = d.y * dist;
        out->z = d.z * dist;
    } else {
        out->x = 0.0f;
        out->y = 1.0f;
        out->z = 0.0f;
    }
    *distOut = dist;
    return best;
}

revmodel lbl_8046F8FC;   // its constructor runs from __sinit_Msx_cpp
