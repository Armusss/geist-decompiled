// u_8008DCDC.cpp (0x8008DCDC-0x80093BF0): the animation system: a table of 0x50-byte animation entries
// (lbl_804D4718: reference counting, apply/blend, clip lookup), a 300-entry table of 0x28-byte records
// (lbl_804D4724) and the BufferArray<AnimItem> template methods at the end (0x80093A04-0x80093BF0).
// Boundary evidence (the end cut at 0x80093BF0; the next file is u_80093BF0.cpp, 2D drawing):
// - .sdata2: this file's pool is 0x804D6938-0x804D6960 (0.0f, u32 int-to-float double, 1.0f, -1.0f, 2^-15,
//   s32 int-to-float double); the next file has its own 0.0f/1.0f/doubles (0x804D69BC/0x804D69C0/0x804D69D0/
//   0x804D6A10). fn_80093B3C is the last reader of this pool, fn_80093BF0 the first of the next.
// - .sbss: only 0x804D4718-0x804D4727 is touched here; the next file uses 0x804D4728-0x804D4763.
// - BufferDestroy<AnimItem> (0x80093BCC, empty destructor loop over 0x5C-byte records, no data) is the partner of fn_80093B3C (the
//   constructor loop, which reads this pool's 0.0f) and is called from Append (0x80093AC4), so it stays here.
// G4 note: fn_80092E88 has the GC/2.0 pre-stwu load fingerprint (lwz r6,0x24(r3) / lfs before stwu); the file
// stays on GC/1.3.2 (per-file compiler changes need the user's approval).
// The undrafted functions are declared with a TODO.
// Names are descriptive guesses; unmatched against retail unless noted.

typedef unsigned char u8;
typedef unsigned short u16;

typedef signed short s16;
typedef unsigned long u32;

#include "game/types.h"
#include "game/bufarray.h"

struct StreamEntry;
int StreamRead(int type, StreamEntry* e, void (*cb)(int, void*, void*), void* arg);   // 0x8017C32C
void StreamFree(void* p);                                                            // 0x8017C1F4

// One key frame of a clip (8 bytes).
struct AnimKey {
    u16 time;                 // 0x00 (frame number)
    u16 events;               // 0x02 (one bit per clip event)
    signed char* vis;         // 0x04 (per node: visibility state)
};

// One bone track of a clip (0xC bytes).
struct AnimTrackInfo {
    s16 bone;                 // 0x00 (model bone, -1 none)
    u8 pad02[0x04 - 0x02];    // 0x02
    u16 rotFirst;             // 0x04 (first rotation key)
    u16 rotCount;             // 0x06
    u16 posFirst;             // 0x08 (first position key)
    u16 posCount;             // 0x0A
};

// One rotation key: from frame time on, rotation number index.
struct AnimRotKey {
    u16 time;                 // 0x00
    u16 index;                // 0x02
};

// A packed unit quaternion: x, y, z in 1/32768, w rebuilt from them.
struct AnimRot {
    s16 x, y, z;
};

// One animation table entry (0x50 bytes; only the fields used here). Starts with a stream entry header.
struct AnimEntry {
    u16 type;                 // 0x00 (1 = loaded clip, 2 = load requested, 3 = loaded and freeable, 4)
    u8 flag;                  // 0x02
    u8 pad03;                 // 0x03
    int id;                   // 0x04
    int size;                 // 0x08
    u8 pad0C[0x1C - 0x0C];    // 0x0C
    u32 unk1C;                // 0x1C
    AnimKey* data;            // 0x20 (the key frames)
    AnimTrackInfo* tracks;    // 0x24
    Vec3* positions;          // 0x28
    AnimRot* rots;            // 0x2C (padded to a word)
    AnimRotKey* rotKeys;      // 0x30
    int* nodes;               // 0x34 (model node ids)
    u32* eventNames;          // 0x38 (name hash per event bit)
    u8* visData;              // 0x3C
    u16 unk40;                // 0x40 (key count)
    u16 unk42;                // 0x42 (track count)
    u16 unk44;                // 0x44
    u16 unk46;                // 0x46
    u16 unk48;                // 0x48
    u16 numNodes;             // 0x4A
    u16 unk4C;                // 0x4C
    u16 visBytes;             // 0x4E
};

// The table file (magic 50, count, then the entries).
struct AnimTable {
    int magic;                // 0x00
    u8 pad04[0x04];           // 0x04
    int count;                // 0x08
    AnimEntry* entries;       // 0x0C
};

extern AnimTable* lbl_804D4718;
extern int lbl_804D4720;
extern int lbl_804D471C;
extern int lbl_804D2A48;

// One playback position of a record: the clip, the frame time and the frame time of the previous step.
struct AnimTrack {
    AnimTrack() {
        anim = 0;
        prevTime = 0.0f;
        time = 0.0f;
    }

    int anim;                 // 0x00 (table index, -1 none)
    float prevTime;           // 0x04
    float time;               // 0x08
};

// Called for a clip event (and when the clip ends) with the event's name hash and the owner of the request;
// returning 0 stops the remaining events.
typedef int (*AnimEventFn)(u32 event, void* owner);

// A playback request: which clip, how fast, and who hears about its events (0x18 bytes).
struct AnimRequest {
    int anim;                 // 0x00 (-1 none)
    int flags;                // 0x04
    float speed;              // 0x08
    AnimEventFn callback;     // 0x0C
    int msgTarget;            // 0x10 (message 0xC06 goes here when there is no callback; -1 none)
    void* owner;              // 0x14
};

// One 0x5C-byte record of a record set.
struct AnimItem {
    s16 state;                // 0x00
    s16 unk02;                // 0x02
    Vec3 unk04;               // 0x04 (x, y: blend-out length; z: blend time left)
    AnimTrack prev;           // 0x10 (the clip blended out)
    AnimTrack cur;            // 0x1C
    AnimRequest request;      // 0x28
    AnimRequest next;     // 0x40
    float unk58;              // 0x58 (blend weight)

    AnimItem() {
        request.anim = -1;
        request.speed = 0.0f;
        request.callback = 0;
        request.msgTarget = -1;
        request.owner = 0;
        next.anim = -1;
        next.speed = 0.0f;
        next.callback = 0;
        next.msgTarget = -1;
        next.owner = 0;
        state = 0;
        unk02 = 0;
        unk04.x = 0.0f;
        unk04.y = 0.0f;
        unk04.z = 0.0f;
    }
    ~AnimItem() {}
};


// The record array behind a record set's +0x14 (vtable 0x80398608); its methods close the file
// (0x80093A04-0x80093BF0).
typedef BufferArray<AnimItem> AnimRecordArray;

// A record set (0x28 bytes); lbl_804D4724 points at 300 of them (fn_800938C4).
struct AnimRecSet {
    AnimRecSet() {
        active = 0;
        unk04 = 0;
        unk08 = -1;
        owner = 0;
        unk10 = 0.0f;
    }

    int active;               // 0x00
    int unk04;                // 0x04
    int unk08;                // 0x08
    int owner;                // 0x0C
    float unk10;              // 0x10
    AnimRecordArray items;    // 0x14
};

extern AnimRecSet* lbl_804D4724;

extern "C" void fn_80092E88(AnimEntry* e, int track, Vec3* out, float time);
struct AnimBonePose;
struct AnimMask;

int GunBlockClear8017BD20(void* p);        // 0x8017BD20
void GunBlockClear8017BCD0(void* p);       // 0x8017BCD0
void GunStateFinish8017BC5C(void* p);      // 0x8017BC5C
void GunStateTimerTick8017BAD0(void* p);   // 0x8017BAD0
void GunStateStep8017BBBC(void* p);        // 0x8017BBBC
void GunStateAbort8017BB74(void* p);       // 0x8017BB74
void GunStateAbort8017BB98(void* p);       // 0x8017BB98

extern "C" void fn_80091BF4(AnimItem* item);
void Fn8008E33C(int set, int index, float t);

// Record index of a set, growing the record array up to it. Retail has this block four times in fn_8008DE4C.
static inline void AnimRecordsResize(AnimRecordArray* items, int count) {
    items->Resize(count);
}

static inline AnimItem* AnimRecSetItem(AnimRecSet* r, int index) {
    if (index < 0) {
        return 0;
    }
    if (index >= r->items.Count()) {
        AnimRecordsResize(&r->items, index + 1);
        if (index >= r->items.Count()) {
            return 0;
        }
    }
    return &r->items[index];
}

static inline AnimItem* AnimItemGet(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            return AnimRecSetItem(r, index);
        }
    }
    return 0;
}

static inline void AnimItemReset(int set, int index) {
    AnimItem* item = AnimItemGet(set, index);
    if (item != 0) {
        item->state = 0;
        item->request.anim = -1;
        item->next.anim = -1;
        item->prev.anim = -1;
        item->cur.anim = -1;
    }
}

// Queues anim on record index of set `set` if the clip has frames. speed, callback, msg and owner are stored with
// the request.
static inline int AnimItemSetNext(int set, int index, int anim, int flags, float speed, AnimEventFn callback, int msg,
                                  void* owner) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0 && lbl_804D4718 != 0 && anim >= 0 && anim < lbl_804D4718->count) {
            AnimTable* t = lbl_804D4718;
            if (t != 0 && anim >= 0 && anim < t->count) {
                if ((t->entries[anim].unk40 != 0 && t->entries[anim].unk42 != 0) || t->entries[anim].unk44 != 0 ||
                    t->entries[anim].unk46 != 0 || t->entries[anim].unk48 != 0) {
                    AnimItem* item = AnimItemGet(set, index);
                    if (item == 0) {
                        return 0;
                    }
                    int stored = flags;
                    if (flags & 0x10000) {
                        stored &= ~0x10000;
                    }
                    item->next.anim = anim;
                    item->next.flags = stored;
                    item->next.speed = speed;
                    item->next.callback = callback;
                    item->next.msgTarget = msg;
                    item->next.owner = owner;
                    r->unk04 = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Starts animation anim (or, with -1, only restarts the current one) in record index of record set `set`.
extern "C" void fn_8008DE4C(int set, int index, int anim, int flags);
void fn_8008DE4C(int set, int index, int anim, int flags) {
    if (set >= 0 && set < 300) {
        if (lbl_804D4724[set].active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                if (anim != -1) {
                    AnimItemReset(set, index);
                    AnimItemSetNext(set, index, anim, flags, 0.0f, 0, -1, 0);
                    fn_80091BF4(item);
                }
                Fn8008E33C(set, index, 0.0f);
                AnimItem* started = AnimItemGet(set, index);
                if (started != 0 && started->state == 1) {
                    started->state = 2;
                }
            }
        }
    }
}

// Changes the request flags of record index of set `set` (clears the bits of clear, then sets those of add) and
// returns the new flags.
extern "C" int fn_8008DCDC(int set, int index, int add, int clear);
int fn_8008DCDC(int set, int index, int add, int clear) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0;
            }
            item->request.flags &= ~clear;
            item->request.flags |= add;
            return item->request.flags;
        }
    }
    return 0;
}

// Calls fn_8008DE4C with the last argument cleared.
extern "C" void fn_8008DE28(int a, int b, int c);
void fn_8008DE28(int a, int b, int c) {
    fn_8008DE4C(a, b, c, 0);
}

// Same helper as ClampF in u_80161FF4.cpp (the bounds are loaded into the result register first).
static inline float ClampF(float v, float lo, float hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

extern "C" void fn_80091E60(AnimTrack* track, int owner, int id);

// Moves record index of set `set` to the fraction t (0..1) of its current clip.
void Fn8008E33C(int set, int index, float t) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                int anim = item->request.anim;
                if (lbl_804D4718 != 0 && anim >= 0 && anim < lbl_804D4718->count) {
                    AnimEntry* e = &lbl_804D4718->entries[anim];
                    if (e->type == 1 && e->data != 0) {
                        AnimTable* table = lbl_804D4718;
                        if (table != 0 && anim >= 0 && anim < table->count) {
                            if ((e->unk40 != 0 && e->unk42 != 0) || table->entries[anim].unk44 != 0 ||
                                table->entries[anim].unk46 != 0 || table->entries[anim].unk48 != 0) {
                                float frac = ClampF(t, 0.0f, 1.0f);
                                float time = ClampF(e->unk1C * frac, 0.0f, e->unk1C);
                                item->prev.anim = -1;
                                item->unk04.z = 0.0f;
                                item->cur.anim = anim;
                                item->cur.prevTime = time;
                                item->cur.time = time;
                                fn_80091E60(&item->cur, r->owner, r->unk08);
                                r->unk04 = 0;
                            }
                        }
                    }
                }
            }
        }
    }
}

// Returns the current position of record index of set `set` as a fraction of its clip (0 when not playing).
extern "C" float fn_8008E5CC(int set, int index);
float fn_8008E5CC(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0.0f;
            }
            int anim = item->request.anim;
            if (lbl_804D4718 != 0 && anim >= 0 && anim < lbl_804D4718->count) {
                AnimEntry* e = &lbl_804D4718->entries[anim];
                if (e->type == 1 && e->data != 0) {
                    AnimTable* table = lbl_804D4718;
                    if (table != 0 && anim >= 0 && anim < table->count) {
                        if ((e->unk40 != 0 && e->unk42 != 0) || table->entries[anim].unk44 != 0 ||
                            table->entries[anim].unk46 != 0 || table->entries[anim].unk48 != 0) {
                            return item->cur.time / (float)e->unk1C;
                        }
                    }
                }
            }
        }
    }
    return 0.0f;
}

// Returns whether animation index i is a loaded clip with data.
extern "C" int fn_8008E7D0(int i);
int fn_8008E7D0(int i) {
    AnimTable* t = lbl_804D4718;
    u8 ok = 0;
    if (t != 0 && i >= 0 && i < t->count) {
        if (t->entries[i].type == 1 && t->entries[i].data != 0) {
            ok = 1;
        }
    }
    return ok;
}

// Sets the playback speed of record index of set `set`.
extern "C" void fn_8008E824(int set, int index, float speed);
void fn_8008E824(int set, int index, float speed) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                item->request.speed = speed;
            }
        }
    }
}
// Returns whether every clip the records of set `set` play or queue is loaded.
extern "C" int fn_8008E964(int set);
int fn_8008E964(int set) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            for (u32 i = 0; i < r->items.Count(); i++) {
                AnimItem* item = &r->items[i];
                AnimTable* t = lbl_804D4718;
                int anim = item->request.anim;
                if (t != 0 && anim >= 0 && anim < t->count) {
                    if (!(t != 0 && anim >= 0 && anim < t->count && t->entries[anim].type == 1 &&
                          t->entries[anim].data != 0)) {
                        return 0;
                    }
                }
                anim = item->next.anim;
                if (t != 0 && anim >= 0 && anim < t->count) {
                    if (!(t != 0 && anim >= 0 && anim < t->count && t->entries[anim].type == 1 &&
                          t->entries[anim].data != 0)) {
                        return 0;
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}
// Returns the state of record index of set `set` (0 when there is none).
extern "C" int fn_8008EA9C(int set, int index);
int fn_8008EA9C(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0;
            }
            return item->state;
        }
    }
    return 0;
}
// Returns the clip record index of set `set` is playing (-1 when it is not playing).
extern "C" int fn_8008EBE0(int set, int index);
int fn_8008EBE0(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return -1;
            }
            if (item->state == 1) {
                return item->request.anim;
            }
        }
    }
    return -1;
}
// The pose of one bone as the clip sampler builds it (0x1C bytes; 254 fit the 0x1BC8-byte scratch buffer).
struct AnimBonePose {
    Quat rot;                 // 0x00
    Vec3 pos;                 // 0x10
};

// One bit per bone: whether the rotation / position was already written by an earlier track.
struct AnimMask {
    u32 rot[8];
    u32 pos[8];
};

extern "C" void fn_8008FBD8(AnimTrack* track, const u8* map, AnimBonePose* pose, AnimMask* mask, float weight);

u8* ModelAnimate(int model, char* bones, int mode);
int ModelBoneCount(int model);
void* ScratchAAlloc(int size);

// Samples key frame `frame` of clip anim into pose (bones mapped by map).
extern "C" int fn_8008ED30(int anim, int frame, AnimBonePose* pose, const u8* map);
int fn_8008ED30(int anim, int frame, AnimBonePose* pose, const u8* map) {
    if (lbl_804D4718 != 0 && anim >= 0 && anim < lbl_804D4718->count) {
        AnimTable* t = lbl_804D4718;
        if (t != 0 && anim >= 0 && anim < t->count) {
            if (t->entries[anim].type == 1 && t->entries[anim].data != 0 && frame >= 0 &&
                frame < t->entries[anim].unk40) {
                AnimTrack track;
                AnimMask mask;
                track.anim = anim;
                track.prevTime = 0.0f;
                track.time = lbl_804D4718->entries[anim].data[frame].time;
                fn_8008FBD8(&track, map, pose, &mask, 1.0f);
                return 1;
            }
        }
    }
    return 0;
}

// Samples key frame `frame` of clip anim for model, writing each bone's position and rotation.
extern "C" int fn_8008EE1C(int anim, int frame, int model, Vec3* pos, Quat* rot);
int fn_8008EE1C(int anim, int frame, int model, Vec3* pos, Quat* rot) {
    AnimBonePose* pose = (AnimBonePose*)ScratchAAlloc(254 * sizeof(AnimBonePose));
    if (lbl_804D4718 != 0 && anim >= 0 && anim < lbl_804D4718->count) {
        AnimTable* t = lbl_804D4718;
        if (t != 0 && anim >= 0 && anim < t->count) {
            if (t->entries[anim].type == 1 && t->entries[anim].data != 0 && frame >= 0 &&
                frame < t->entries[anim].unk40) {
                AnimTrack track;
                AnimMask mask;
                u8* map = ModelAnimate(model, (char*)pose, 1);
                track.anim = anim;
                track.prevTime = 0.0f;
                track.time = lbl_804D4718->entries[anim].data[frame].time;
                fn_8008FBD8(&track, map, pose, &mask, 1.0f);
                int count = ModelBoneCount(model);
                for (int i = 0; i < count; i++) {
                    rot[i].x = pose[i].rot.x;
                    rot[i].y = pose[i].rot.y;
                    rot[i].z = pose[i].rot.z;
                    rot[i].w = pose[i].rot.w;
                    pos[i].x = pose[i].pos.x;
                    pos[i].y = pose[i].pos.y;
                    pos[i].z = pose[i].pos.z;
                }
                return 1;
            }
        }
    }
    return 0;
}

// Returns the 16-bit field at +0x40 of animation i, or 0.
extern "C" int fn_8008F054(int i);
int fn_8008F054(int i) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        return t->entries[i].unk40;
    }
    return 0;
}

//@@8008F090
// Returns the word at +0x1C of animation i as a float, or -1.
extern "C" float fn_8008F090(int i);
float fn_8008F090(int i) {
    AnimTable* t = lbl_804D4718;
    if (t == 0 || i < 0 || i >= t->count) {
        return -1.0f;
    }
    return t->entries[i].unk1C;
}
//@@end
// Returns the blend time left on record index of set `set`.
extern "C" float fn_8008F0EC(int set, int index);
float fn_8008F0EC(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0.0f;
            }
            return item->unk04.z;
        }
    }
    return 0.0f;
}
// Sets the blend-out length of record index of set `set` (0 when blend is 0).
extern "C" void fn_8008F230(int set, int index, int blend, float time);
void fn_8008F230(int set, int index, int blend, float time) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                if (blend != 0) {
                    item->unk04.x = time;
                } else {
                    item->unk04.x = 0.0f;
                }
            }
        }
    }
}
// Takes the accumulated value at +0x10 of set `set` (as an int) and stops its first record.
extern "C" int fn_8008F378(int set);
int fn_8008F378(int set) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            float value = r->unk10;
            r->unk10 = 0.0f;
            AnimItemReset(set, 0);
            return value;
        }
    }
    return 0;
}

// Empty hooks called from many units.
extern "C" void fn_8008F4E8();
void fn_8008F4E8() {}
extern "C" void fn_8008F4EC();
void fn_8008F4EC() {}

// Sets the blend weight of record index of set `set`.
extern "C" void fn_8008F4F0(int set, int index, float weight);
void fn_8008F4F0(int set, int index, float weight) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                item->unk58 = weight;
            }
        }
    }
}
extern "C" int fn_8008F8C4(AnimItem* item, const u8* map, AnimBonePose* pose, AnimMask* mask);
extern "C" void C_QUATSlerp(const Quat* p, const Quat* q, Quat* r, float t);

// Poses count bones of record set `set`: every record's clips are sampled and blended over bones by its weight.
void AnimApply(int set, char* bones, int map, int count) {
    AnimBonePose* pose = (AnimBonePose*)ScratchAAlloc(254 * sizeof(AnimBonePose));
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            for (u32 i = 0; i < r->items.Count(); i++) {
                AnimMask mask;
                int k;
                for (k = 0; k < 8; k++) mask.rot[k] = 0;
                for (k = 0; k < 8; k++) mask.pos[k] = 0;
                if (fn_8008F8C4(&r->items[i], (const u8*)map, pose, &mask) != 0) {
                    float weight = r->items[i].unk58;
                    if (weight > 0.0f) {
                        if (weight >= 1.0f) {
                            AnimBonePose* src = pose;
                            AnimBonePose* dst = (AnimBonePose*)bones;
                            for (int b = 0; b < count; src++, dst++, b++) {
                                if ((1 << (b & 0x1F)) & mask.rot[b / 32]) {
                                    dst->rot.x = src->rot.x;
                                    dst->rot.y = src->rot.y;
                                    dst->rot.z = src->rot.z;
                                    dst->rot.w = src->rot.w;
                                }
                                if ((1 << (b & 0x1F)) & mask.pos[b / 32]) {
                                    dst->pos.x = src->pos.x;
                                    dst->pos.y = src->pos.y;
                                    dst->pos.z = src->pos.z;
                                }
                            }
                        } else {
                            float inv = 1.0f - weight;
                            AnimBonePose* dst = (AnimBonePose*)bones;
                            AnimBonePose* src = pose;
                            for (int b = 0; b < count; dst++, src++, b++) {
                                if ((1 << (b & 0x1F)) & mask.rot[b / 32]) {
                                    C_QUATSlerp(&dst->rot, &src->rot, &dst->rot, weight);
                                }
                                if ((1 << (b & 0x1F)) & mask.pos[b / 32]) {
                                    dst->pos.x = dst->pos.x * inv + src->pos.x * weight;
                                    dst->pos.y = dst->pos.y * inv + src->pos.y * weight;
                                    dst->pos.z = dst->pos.z * inv + src->pos.z * weight;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
// Samples the record's clips into pose: the previous clip first while blending out of it.
extern "C" int fn_8008F8C4(AnimItem* item, const u8* map, AnimBonePose* pose, AnimMask* mask);
int fn_8008F8C4(AnimItem* item, const u8* map, AnimBonePose* pose, AnimMask* mask) {
    AnimTable* t = lbl_804D4718;
    if (t != 0) {
        if (item->cur.anim >= 0 && item->cur.anim < t->count) {
            if (t != 0 && item->cur.anim >= 0 && item->cur.anim < t->count) {
                if ((t->entries[item->cur.anim].unk40 != 0 && t->entries[item->cur.anim].unk42 != 0) ||
                    t->entries[item->cur.anim].unk44 != 0 || t->entries[item->cur.anim].unk46 != 0 ||
                    t->entries[item->cur.anim].unk48 != 0) {
                    if (item->cur.time >= 0.0f && item->cur.time <= (float)t->entries[item->cur.anim].unk1C) {
                        if (t != 0 && item->cur.anim >= 0 && item->cur.anim < t->count && t->entries[item->cur.anim].type == 1 &&
                            t->entries[item->cur.anim].data != 0) {
                            if (item->unk04.z > 0.0f) {
                                if ((!(t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count) &&
                                     (t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count &&
                                      ((t->entries[item->prev.anim].unk40 != 0 &&
                                        t->entries[item->prev.anim].unk42 != 0) ||
                                       t->entries[item->prev.anim].unk44 != 0 ||
                                       t->entries[item->prev.anim].unk46 != 0 ||
                                       t->entries[item->prev.anim].unk48 != 0) &&
                                      item->prev.time >= 0.0f &&
                                      item->prev.time <= (float)t->entries[item->prev.anim].unk1C)) ||
                                    !(t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count &&
                                      t->entries[item->prev.anim].type == 1 &&
                                      t->entries[item->prev.anim].data != 0)) {
                                    item->prev.anim = -1;
                                    item->unk04.z = 0.0f;
                                    fn_8008FBD8(&item->cur, map, pose, mask, 1.0f);
                                } else {
                                    float weight = ClampF(1.0f - item->unk04.z / item->unk04.y, 0.0f, 1.0f);
                                    fn_8008FBD8(&item->prev, map, pose, mask, 1.0f);
                                    fn_8008FBD8(&item->cur, map, pose, mask, weight);
                                }
                            } else {
                                fn_8008FBD8(&item->cur, map, pose, mask, 1.0f);
                            }
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

extern "C" void fn_800929C0(AnimEntry* e, int track, Quat* out, float t);

// Returns whether the bone's bit was already set, and sets it.
static inline int AnimMaskTestSet(u32* bits, int word, int shift) {
    if (bits[word] & (1 << shift)) {
        return 1;
    }
    bits[word] |= 1 << shift;
    return 0;
}

// Writes the clip's tracks at track->time into pose (bones mapped by map), blending by weight.
void fn_8008FBD8(AnimTrack* track, const u8* map, AnimBonePose* pose, AnimMask* mask, float weight) {
    int anim = track->anim;
    AnimTable* t = lbl_804D4718;
    AnimEntry* e = &t->entries[anim];
    if (t != 0 && anim >= 0 && anim < t->count && e->type == 1) {
        if (e->data == 0) {
            return;
        }
        float time = track->time;
        if (weight > 0.0f) {
            if (weight >= 1.0f) {
                if (map == 0) {
                    fn_800929C0(e, 0, &pose->rot, time);
                    fn_80092E88(e, 0, &pose->pos, time);
                    mask->rot[0] |= 1;
                    mask->pos[0] |= 1;
                } else {
                    int count = e->unk42;
                    AnimTrackInfo* info = e->tracks;
                    for (int i = 0; i < count; info++, i++) {
                        int index = info->bone;
                        if (index >= 0) {
                            int bone = map[index];
                            if (bone != 0xFF) {
                                AnimBonePose* p = &pose[bone];
                                fn_800929C0(e, i, &p->rot, time);
                                fn_80092E88(e, i, &p->pos, time);
                                mask->rot[bone / 32] |= 1 << (bone & 0x1F);
                                mask->pos[bone / 32] |= 1 << (bone & 0x1F);
                            }
                        }
                    }
                }
            } else {
                if (map == 0) {
                    if (AnimMaskTestSet(mask->rot, 0, 0)) {
                        Quat rot;
                        fn_800929C0(e, 0, &rot, time);
                        C_QUATSlerp(&pose->rot, &rot, &pose->rot, weight);
                    } else {
                        fn_800929C0(e, 0, &pose->rot, time);
                    }
                    if (AnimMaskTestSet(mask->pos, 0, 0)) {
                        Vec3 pos;
                        fn_80092E88(e, 0, &pos, time);
                        float inv = 1.0f - weight;
                        pose->pos.x = pose->pos.x * inv + pos.x * weight;
                        pose->pos.y = pose->pos.y * inv + pos.y * weight;
                        pose->pos.z = pose->pos.z * inv + pos.z * weight;
                    } else {
                        fn_80092E88(e, 0, &pose->pos, time);
                    }
                } else {
                    float inv = 1.0f - weight;
                    int count = e->unk42;
                    AnimTrackInfo* info = e->tracks;
                    for (int i = 0; i < count; info++, i++) {
                        int index = info->bone;
                        if (index >= 0) {
                            int bone = map[index];
                            if (bone != 0xFF) {
                                AnimBonePose* p = &pose[bone];
                                if (AnimMaskTestSet(mask->rot, bone / 32, bone & 0x1F)) {
                                    Quat rot;
                                    fn_800929C0(e, i, &rot, time);
                                    C_QUATSlerp(&p->rot, &rot, &p->rot, weight);
                                } else {
                                    fn_800929C0(e, i, &p->rot, time);
                                }
                                if (AnimMaskTestSet(mask->pos, bone / 32, bone & 0x1F)) {
                                    Vec3 pos;
                                    fn_80092E88(e, i, &pos, time);
                                    p->pos.x = p->pos.x * inv + pos.x * weight;
                                    p->pos.y = p->pos.y * inv + pos.y * weight;
                                    p->pos.z = p->pos.z * inv + pos.z * weight;
                                } else {
                                    fn_80092E88(e, i, &p->pos, time);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
// Restarts record index of set `set` if it had ended (state 2 -> 1). Retail does not check the record for null.
extern "C" void fn_8008FFFC(int set, int index);
void fn_8008FFFC(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item->state == 2) {
                item->state = 1;
            }
        }
    }
}
//@@80090138
extern "C" void fn_80090138(int i);
void fn_80090138(int i) {
    int off;
    AnimRecSet* r;
    u32 k;
    if (i >= 0 && i < 300) {
        r = &lbl_804D4724[i];
        if (r->active != 0) {
            for (k = 0, off = 0; k < r->items.Count(); k++, off += sizeof(AnimItem)) {
                if (*(s16*)((u8*)r->items.Begin() + off) == 1) *(s16*)((u8*)r->items.Begin() + off) = 2;
            }
        }
    }
}
//@@end
// Ends record index of set `set` (state 1 -> 2).
void Fn800901AC(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item != 0) {
                if (item->state == 1) {
                    item->state = 2;
                }
            }
        }
    }
}
// Stops every record of set `set`.
extern "C" void fn_800902F0(int set);
void fn_800902F0(int set) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            for (u32 i = 0; i < r->items.Count(); i++) {
                if (set >= 0 && set < 300 && lbl_804D4724[set].active != 0) {
                    AnimItem* item = &r->items[i];
                    item->state = 0;
                    item->request.anim = -1;
                    item->next.anim = -1;
                    item->prev.anim = -1;
                    item->cur.anim = -1;
                }
            }
        }
    }
}
// Stops record index of set `set` and returns the clip it had requested (-1 when the set is not in use).
extern "C" int fn_80090390(int set, int index);
int fn_80090390(int set, int index) {
    int anim = -1;
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0;
            }
            anim = item->request.anim;
            item->state = 0;
            item->request.anim = -1;
            item->next.anim = -1;
            item->prev.anim = -1;
            item->cur.anim = -1;
        }
    }
    return anim;
}
// Returns the callback of record index of set `set`'s request (0 when there is none).
extern "C" AnimEventFn fn_800904F0(int set, int index);
AnimEventFn fn_800904F0(int set, int index) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0;
            }
            return item->request.callback;
        }
    }
    return 0;
}
// Sets the callback and its owner on both the current and the queued request of record index of set `set`.
extern "C" int fn_80090634(int set, int index, AnimEventFn callback, void* owner);
int fn_80090634(int set, int index, AnimEventFn callback, void* owner) {
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = AnimItemGet(set, index);
            if (item == 0) {
                return 0;
            }
            item->request.callback = callback;
            item->request.owner = owner;
            item->next.callback = callback;
            item->next.owner = owner;
            return 1;
        }
    }
    return 0;
}
// Queues anim on record index of set `set` with a playback speed, a message id and its owner.
extern "C" int fn_80090778(int set, int index, int anim, int flags, int msg, void* owner, float speed);
int fn_80090778(int set, int index, int anim, int flags, int msg, void* owner, float speed) {
    return AnimItemSetNext(set, index, anim, flags, speed, 0, msg, owner);
}

// Queues anim on record index of set `set` with a playback speed, a callback and its owner.
extern "C" int fn_80090974(int set, int index, int anim, int flags, AnimEventFn callback, void* owner, float speed);
int fn_80090974(int set, int index, int anim, int flags, AnimEventFn callback, void* owner, float speed) {
    return AnimItemSetNext(set, index, anim, flags, speed, callback, -1, owner);
}

// Queues anim on record index of set `set` with a playback speed only.
extern "C" int fn_80090B74(int set, int index, int anim, int flags, float speed);
int fn_80090B74(int set, int index, int anim, int flags, float speed) {
    return AnimItemSetNext(set, index, anim, flags, speed, 0, -1, 0);
}

//@@80090D6C
// Releases record set i and erases its records.
extern "C" void fn_80090D6C(int i);
void fn_80090D6C(int i) {
    if (lbl_804D4724 != 0 && i >= 0 && i < 300) {
        AnimRecSet* r = &lbl_804D4724[i];
        if (r->active != 0) {
            AnimItem* first;
            AnimItem* last;
            r->active = 0;
            first = r->items.Begin();
            last = r->items.End();
            r->items.Erase((char*)first, (last - first) * sizeof(AnimItem));
        }
    }
}
//@@end
//@@80090DF8
static inline void AnimRecSetResetItems(AnimRecSet* r) {
    AnimItem* it;
    u32 k;
    int off;
    for (k = 0, off = 0; k < r->items.Count(); k++, off += sizeof(AnimItem)) {
        it = (AnimItem*)((u8*)r->items.Begin() + off);
        it->state = 0;
        it->request.anim = -1;
        it->next.anim = -1;
        it->prev.anim = -1;
        it->cur.anim = -1;
        it->unk04.x = 0.0f;
        it->unk04.y = 0.0f;
        it->unk04.z = 0.0f;
        it->unk58 = 1.0f;
    }
}

extern "C" int fn_80090DF8(int i, int owner);
int fn_80090DF8(int i, int owner) {
    if (i >= 0 && i < 300) {
        AnimRecSet* r = &lbl_804D4724[i];
        if (r->active != 0) {
            AnimRecSetResetItems(r);
            r->unk10 = 0.0f;
            r->owner = owner;
            return i;
        }
    }
    return -1;
}
//@@end
// Takes a free record set for model (-2: a single record), gives it one record and returns its index or -1.
extern "C" int fn_80090EA4(int owner, int model);
int fn_80090EA4(int owner, int model) {
    AnimRecSet* r;
    int found = -1;
    if ((model != -2 ? ModelBoneCount(model) : 1) <= 0) {
        return -1;
    }
    for (int i = 0; i < 300; i++) {
        if (lbl_804D4724[i].active == 0) {
            found = i;
            break;
        }
    }
    if (found == -1) {
        return -1;
    }
    r = &lbl_804D4724[found];
    r->active = 1;
    r->items.Resize(1);
    r->unk08 = owner;
    r->owner = model;
    AnimRecSetResetItems(r);
    r->unk10 = 0.0f;
    return found;
}
extern "C" int SendMsg(int to, int msg, void* data);

// Payload of message 0xC06, sent when a record's clip ends and no callback is set.
struct AnimEndMsg {
    int sender;               // 0x00
    u32 event;                // 0x04
    void* owner;              // 0x08
    int id;                   // 0x0C (the record set's unk08)
    int model;                // 0x10 (the record set's owner)
};

extern "C" void fn_8009180C(AnimRecSet* r, AnimItem* item, Vec3* delta, float t);

// Advances every record of set `set` by t, ending and starting clips; out receives the blended root movement.
void Fn800910FC(int set, int out, float t) {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0 && !(r->items[0].request.flags & 0x10000)) {
            for (u32 i = 0; i < r->items.Count(); i++) {
                if (lbl_804D4718 != 0 && r->items[i].next.anim >= 0 && r->items[i].next.anim < lbl_804D4718->count) {
                    int model = r->owner;
                    int id = r->unk08;
                    if (lbl_804D4718 != 0 && r->items[i].request.anim >= 0 && r->items[i].request.anim < lbl_804D4718->count) {
                        if (r->items[i].request.callback != 0) {
                            r->items[i].request.callback(0x35C59BC5, r->items[i].request.owner);
                        } else if (r->items[i].request.msgTarget != -1) {
                            AnimEndMsg msg;
                            msg.event = 0x35C59BC5;
                            msg.sender = 0;
                            msg.owner = r->items[i].request.owner;
                            msg.id = id;
                            msg.model = model;
                            SendMsg(r->items[i].request.msgTarget, 0xC06, &msg);
                        }
                    }
                    fn_80091BF4(&r->items[i]);
                } else {
                    AnimItem* item = &r->items[i];
                    if (item->state == 3 && lbl_804D4718 != 0 && item->request.anim >= 0 && item->request.anim < lbl_804D4718->count) {
                        AnimEntry* e = &lbl_804D4718->entries[item->request.anim];
                        if (e->type == 1 && e->data != 0) {
                            item->state = 1;
                        }
                    }
                }
                switch (r->items[i].state) {
                case 1: {
                    AnimItem* item = &r->items[i];
                    if (lbl_804D4718 != 0 && item->request.anim >= 0 && item->request.anim < lbl_804D4718->count &&
                        lbl_804D4718->entries[item->request.anim].type == 1 && lbl_804D4718->entries[item->request.anim].data != 0) {
                        r->unk04 = 0;
                        Vec3 delta;
                        fn_8009180C(r, &r->items[i], &delta, t);
                        if (r->items[i].request.flags & 8) {
                            float weight = r->items[i].unk58;
                            float inv = 1.0f - weight;
                            x = x * inv + delta.x * weight;
                            y = y * inv + delta.y * weight;
                            z = z * inv + delta.z * weight;
                        }
                    } else {
                        item->state = 3;
                    }
                    break;
                }
                }
            }
        }
    }
    if ((Vec3*)out != 0) {
        ((Vec3*)out)->x = x;
        ((Vec3*)out)->y = y;
        ((Vec3*)out)->z = z;
    }
}

extern "C" float fn_800914AC(AnimItem* item, float height);

// Advances set `set` by t; out receives the root movement, with z replaced by the clip's height change.
extern "C" void fn_800913EC(int set, Vec3* out, float t);
void fn_800913EC(int set, Vec3* out, float t) {
    Vec3 delta;
    delta.x = 0.0f;
    delta.y = 0.0f;
    delta.z = 0.0f;
    if (set >= 0 && set < 300) {
        AnimRecSet* r = &lbl_804D4724[set];
        if (r->active != 0) {
            AnimItem* item = r->items.Begin();
            if (!(item->request.flags & 0x10000)) {
                Fn800910FC(set, (int)&delta, t);
                r->unk10 = fn_800914AC(item, r->unk10);
                delta.z = r->unk10;
            }
        }
    }
    if (out != 0) {
        out->x = delta.x;
        out->y = delta.y;
        out->z = delta.z;
    }
}

// Height change of the record's clip so far, blended with the old clip while blending out of it. Without a
// loaded clip to read, height (the previous value) is kept.
extern "C" float fn_800917A0(AnimEntry* clip, float t);
float fn_800914AC(AnimItem* item, float height) {
    AnimTable* t = lbl_804D4718;
    if (!(!(t != 0 && item->cur.anim >= 0 && item->cur.anim < t->count) &&
          (t != 0 && item->cur.anim >= 0 && item->cur.anim < t->count &&
           ((t->entries[item->cur.anim].unk40 != 0 && t->entries[item->cur.anim].unk42 != 0) ||
            t->entries[item->cur.anim].unk44 != 0 || t->entries[item->cur.anim].unk46 != 0 ||
            t->entries[item->cur.anim].unk48 != 0) &&
           item->cur.time >= 0.0f && item->cur.time <= (float)t->entries[item->cur.anim].unk1C))) {
        if (t != 0 && item->cur.anim >= 0 && item->cur.anim < t->count) {
            AnimEntry* e = &t->entries[item->cur.anim];
            if (e->type == 1) {
                if (e->data == 0) {
                    return height;
                }
                if (item->unk04.z > 0.0f && t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count &&
                    t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count &&
                    ((t->entries[item->prev.anim].unk40 != 0 && t->entries[item->prev.anim].unk42 != 0) ||
                     t->entries[item->prev.anim].unk44 != 0 || t->entries[item->prev.anim].unk46 != 0 ||
                     t->entries[item->prev.anim].unk48 != 0) &&
                    item->prev.time >= 0.0f && item->prev.time <= (float)t->entries[item->prev.anim].unk1C) {
                    if (!(t != 0 && item->prev.anim >= 0 && item->prev.anim < t->count &&
                          t->entries[item->prev.anim].type == 1 && t->entries[item->prev.anim].data != 0)) {
                        item->prev.anim = -1;
                        item->unk04.z = 0.0f;
                        return fn_800917A0(&lbl_804D4718->entries[item->cur.anim], item->cur.time);
                    }
                    float prevHeight = fn_800917A0(&t->entries[item->prev.anim], item->prev.time);
                    float curHeight = fn_800917A0(&lbl_804D4718->entries[item->cur.anim], item->cur.time);
                    float ratio = ClampF(item->unk04.z / item->unk04.y, 0.0f, 1.0f);
                    return ratio * prevHeight + (1.0f - ratio) * curHeight;
                }
                return fn_800917A0(e, item->cur.time);
            }
        }
    }
    return height;
}
//@@800917A0
// Height change of clip track 0 between time 0 and time t.
extern "C" float fn_800917A0(AnimEntry* clip, float t);
float fn_800917A0(AnimEntry* clip, float t) {
    Vec3 end;
    Vec3 start;
    fn_80092E88(clip, 0, &start, 0.0f);
    fn_80092E88(clip, 0, &end, t);
    return end.z - start.z;
}
//@@end
extern "C" void fn_800925C8(AnimRequest* request, AnimTrack* track, int id, int model);
extern "C" void fn_80092428(Vec3* out, AnimTrack* track);

// Plays the record forward by t: runs the clip events, ends or chains clips and adds the root movement to delta.
void fn_8009180C(AnimRecSet* r, AnimItem* item, Vec3* delta, float t) {
    delta->x = 0.0f;
    delta->y = 0.0f;
    delta->z = 0.0f;
    AnimEntry* e = &lbl_804D4718->entries[item->request.anim];
    if (!(lbl_804D4718 != 0 && item->request.anim >= 0 && item->request.anim < lbl_804D4718->count &&
          lbl_804D4718->entries[item->request.anim].type == 1 && lbl_804D4718->entries[item->request.anim].data != 0)) {
        item->state = 3;
        return;
    }
    float step = t * item->request.speed;
    if (item->unk04.z > 0.0f) {
        if (item->unk04.z > step) {
            item->unk04.z -= step;
            return;
        }
        step -= item->unk04.z;
        item->unk04.z = 0.0f;
    }
    float time = item->cur.time + step;
    float length = e->unk1C;
    while (item->state == 1 && time >= length) {
        item->cur.prevTime = item->cur.time;
        item->cur.time = length;
        fn_800925C8(&item->request, &item->cur, r->unk08, r->owner);
        fn_80091E60(&item->cur, r->owner, r->unk08);
        if (item->request.flags & 8) {
            Vec3 move;
            fn_80092428(&move, &item->cur);
            delta->x += move.x;
            delta->y += move.y;
            delta->z += move.z;
        }
        if (lbl_804D4718 != 0 && item->request.anim >= 0 && item->request.anim < lbl_804D4718->count) {
            r->items[0].request.flags |= 0x10000;
            if (item->request.callback != 0) {
                item->request.callback(0x1B83833F, item->request.owner);
            } else if (item->request.msgTarget != -1) {
                AnimEndMsg msg;
                msg.sender = 0;
                msg.event = 0x1B83833F;
                msg.owner = item->request.owner;
                msg.id = r->unk08;
                msg.model = r->owner;
                SendMsg(item->request.msgTarget, 0xC06, &msg);
            }
            r->items[0].request.flags &= ~0x10000;
        }
        if (lbl_804D4718 != 0 && item->next.anim >= 0 && item->next.anim < lbl_804D4718->count) {
            fn_80091BF4(item);
            time -= length;
            length = lbl_804D4718->entries[item->request.anim].unk1C;
            if (item->unk04.z > 0.0f) {
                if (item->unk04.z > time) {
                    item->unk04.z -= time;
                    return;
                }
                time -= item->unk04.z;
                item->unk04.z = 0.0f;
            }
        } else if (lbl_804D4718 != 0 && item->request.anim >= 0 && item->request.anim < lbl_804D4718->count && !(item->request.flags & 0x10) &&
                   (lbl_804D4718->entries[item->request.anim].unk40 != 1 || lbl_804D4718->entries[item->request.anim].unk1C != 0)) {
            time -= length;
            item->cur.prevTime = 0.0f;
            item->cur.time = 0.0f;
        } else {
            item->state = 2;
        }
    }
    if (item->state == 1) {
        item->cur.prevTime = item->cur.time;
        item->cur.time = time;
        fn_800925C8(&item->request, &item->cur, r->unk08, r->owner);
        fn_80091E60(&item->cur, r->owner, r->unk08);
        if (item->request.flags & 8) {
            Vec3 move;
            fn_80092428(&move, &item->cur);
            delta->x += move.x;
            delta->y += move.y;
            delta->z += move.z;
        }
    }
}
extern "C" int sprintf(char* out, const char* format, ...);
const char* OLTFindValue(unsigned long table, int id);

// Makes the queued request the record's current one; the old clip becomes the one blended out.
void fn_80091BF4(AnimItem* item) {
    item->prev = item->cur;
    if (lbl_804D4718 != 0 && item->prev.anim >= 0 && item->prev.anim < lbl_804D4718->count &&
        lbl_804D4718 != 0 && item->prev.anim >= 0 && item->prev.anim < lbl_804D4718->count &&
        ((lbl_804D4718->entries[item->prev.anim].unk40 != 0 && lbl_804D4718->entries[item->prev.anim].unk42 != 0) ||
         lbl_804D4718->entries[item->prev.anim].unk44 != 0 || lbl_804D4718->entries[item->prev.anim].unk46 != 0 ||
         lbl_804D4718->entries[item->prev.anim].unk48 != 0) &&
        item->prev.time >= 0.0f && item->prev.time <= (float)lbl_804D4718->entries[item->prev.anim].unk1C &&
        item->unk04.x != 0.0f && item->request.anim != item->next.anim) {
        item->unk04.y = item->unk04.x;
        item->unk04.z = item->unk04.x;
    } else {
        item->unk04.y = 0.0f;
        item->unk04.z = 0.0f;
    }

    item->request.anim = item->next.anim;
    item->request.flags = item->next.flags;
    item->request.speed = item->next.speed;
    item->request.callback = item->next.callback;
    item->request.msgTarget = item->next.msgTarget;
    item->request.owner = item->next.owner;
    item->next.anim = -1;
    item->cur.anim = item->request.anim;
    item->cur.prevTime = 0.0f;
    item->cur.time = 0.0f;

    if (0.0f == lbl_804D4718->entries[item->request.anim].unk1C) {
        char text[0x100];
        const char* name = OLTFindValue(0x2FA2416F, item->request.anim);
        if (name != 0) {
            sprintf(text, "Bad empty animation ( TotalTime = 0 ) - %s\n", name);
        } else {
            sprintf(text, "Bad empty animation ( TotalTime = 0 )\n");
        }
        item->state = 2;
    } else {
        item->state = fn_8008E7D0(item->request.anim) ? 1 : 3;
    }
}
// Payload of message 0xC02: a clip changes the visibility of a model node.
struct AnimNodeMsg {
    int sender;               // 0x00 (not set)
    int node;                 // 0x04
    int visible;              // 0x08
    int unk0C;                // 0x0C
};

void ModelNodeSetup(int model, int node, int value, int children);

// Index of the last key frame before time t.
static inline int AnimKeyAt(AnimEntry* e, float t) {
    if (t <= 0.0f) {
        return 0;
    }
    if (t >= (float)e->unk1C) {
        return e->unk40 - 1;
    }
    int i;
    for (i = 0; i < e->unk40 && t > (float)e->data[i].time; i++) {
    }
    return i - 1;
}

// Applies the node visibility changes of the clip between the track's previous and current frame to model owner;
// the actor id may override each one through message 0xC02.
void fn_80091E60(AnimTrack* track, int owner, int id) {
    if (owner != -2 && lbl_804D4718 != 0 && track->anim >= 0 && track->anim < lbl_804D4718->count) {
        AnimTable* t = lbl_804D4718;
        int anim = track->anim;
        if (t != 0 && anim >= 0 && anim < t->count && t != 0 && anim >= 0 && anim < t->count &&
            t->entries[anim].type == 1 && t->entries[anim].data != 0) {
            AnimEntry* e = &t->entries[anim];
            if (e != 0) {
                int count = e->unk40;
                if (count > 0) {
                    int off = 0;
                    int numNodes = e->numNodes;
                    for (int i = 0; i < count; i++) {
                        e->data[i].vis = (signed char*)e->visData + off;
                        off += (numNodes + 3) & ~3;
                    }
                }
            }
        }
        if (0.0f != track->prevTime) {
            AnimEntry* e = &lbl_804D4718->entries[track->anim];
            int prevKey = AnimKeyAt(e, track->prevTime);
            int key = AnimKeyAt(e, track->time);
            for (int i = 0; i < lbl_804D4718->entries[anim].numNodes; i++) {
                AnimEntry* clip = &lbl_804D4718->entries[anim];
                int visible = clip->data[key].vis[i];
                int prev = clip->data[prevKey].vis[i];
                if (prev != visible && visible != 0) {
                    int on = visible != -1;
                    AnimNodeMsg msg;
                    msg.node = clip->nodes[i];
                    msg.visible = on;
                    msg.unk0C = 0;
                    if (SendMsg(id, 0xC02, &msg) == 0) {
                        ModelNodeSetup(owner, lbl_804D4718->entries[anim].nodes[i], on, 0);
                    }
                }
            }
        } else {
            AnimEntry* e = &lbl_804D4718->entries[track->anim];
            int key = AnimKeyAt(e, track->time);
            for (int i = 0; i < lbl_804D4718->entries[anim].numNodes; i++) {
                AnimEntry* clip = &lbl_804D4718->entries[anim];
                int visible = clip->data[key].vis[i];
                if (visible != 0) {
                    if (visible == -1) {
                        AnimNodeMsg msg;
                        msg.node = clip->nodes[i];
                        msg.visible = 0;
                        msg.unk0C = 0;
                        if (SendMsg(id, 0xC02, &msg) == 0) {
                            ModelNodeSetup(owner, lbl_804D4718->entries[anim].nodes[i], 0, 0);
                        }
                    } else if (visible == 1) {
                        AnimNodeMsg msg;
                        msg.node = clip->nodes[i];
                        msg.visible = 1;
                        msg.unk0C = 0;
                        if (SendMsg(id, 0xC02, &msg) == 0) {
                            ModelNodeSetup(owner, lbl_804D4718->entries[anim].nodes[i], 1, 0);
                        }
                    }
                }
            }
        }
    }
}
// Root movement of the track's clip between its previous and current time (zero when it cannot be read).
void fn_80092428(Vec3* out, AnimTrack* track) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && track->anim >= 0 && track->anim < t->count && t != 0 && track->anim >= 0 &&
        track->anim < t->count &&
        ((t->entries[track->anim].unk40 != 0 && t->entries[track->anim].unk42 != 0) ||
         t->entries[track->anim].unk44 != 0 || t->entries[track->anim].unk46 != 0 ||
         t->entries[track->anim].unk48 != 0) &&
        track->time >= 0.0f && track->time <= (float)t->entries[track->anim].unk1C && t != 0 && track->anim >= 0 &&
        track->anim < t->count && t->entries[track->anim].type == 1 && t->entries[track->anim].data != 0) {
        AnimEntry* e = &t->entries[track->anim];
        Vec3 start;
        Vec3 end;
        fn_80092E88(e, 0, &start, track->prevTime);
        fn_80092E88(e, 0, &end, track->time);
        out->x = end.x - start.x;
        out->y = end.y - start.y;
        out->z = end.z - start.z;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}
// Fires the clip events of the key frames passed since the previous step, to the request's callback or, as
// message 0xC06, to its message target.
void fn_800925C8(AnimRequest* request, AnimTrack* track, int id, int model) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && request->anim >= 0 && request->anim < t->count && t != 0 && track->anim >= 0 &&
        track->anim < t->count && t != 0 && track->anim >= 0 && track->anim < t->count &&
        ((t->entries[track->anim].unk40 != 0 && t->entries[track->anim].unk42 != 0) ||
         t->entries[track->anim].unk44 != 0 || t->entries[track->anim].unk46 != 0 ||
         t->entries[track->anim].unk48 != 0) &&
        track->time >= 0.0f && track->time <= (float)t->entries[track->anim].unk1C) {
        AnimEntry* e = &t->entries[track->anim];
        int key;
        int prevKey;
        if (0.0f == track->prevTime) {
            prevKey = -1;
            key = AnimKeyAt(e, track->time);
        } else {
            prevKey = AnimKeyAt(e, track->prevTime);
            key = AnimKeyAt(e, track->time);
            if (key == prevKey) {
                return;
            }
        }
        if (request->callback != 0) {
            for (int k = prevKey + 1; k <= key; k++) {
                u32 events = lbl_804D4718->entries[track->anim].data[k].events;
                u32* name = lbl_804D4718->entries[track->anim].eventNames;
                for (; events != 0; events >>= 1, name++) {
                    if (events & 1) {
                        if (request->callback(*name, request->owner) == 0) {
                            return;
                        }
                    }
                }
            }
        } else if (request->msgTarget != -1) {
            for (int k = prevKey + 1; k <= key; k++) {
                u32 events = lbl_804D4718->entries[track->anim].data[k].events;
                u32* name = lbl_804D4718->entries[track->anim].eventNames;
                for (; events != 0; events >>= 1, name++) {
                    if (events & 1) {
                        AnimEndMsg msg;
                        msg.sender = 0;
                        msg.event = *name;
                        msg.owner = request->owner;
                        msg.id = id;
                        msg.model = model;
                        if (SendMsg(request->msgTarget, 0xC06, &msg) == 0) {
                            return;
                        }
                    }
                }
            }
        }
    }
}
extern "C" double __frsqrte(double);
extern "C" float __fres(float);

// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (ps_rsqrte/ps_res); kept in C while the unit does not fully match (as in u_8013CA38).
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

// Unpacks a rotation; retail repeats this block four times.
static inline void AnimRotUnpack(Quat* q, const AnimRot* rot) {
    q->x = rot->x * 3.0517578125e-05f;
    q->y = rot->y * 3.0517578125e-05f;
    q->z = rot->z * 3.0517578125e-05f;
    float w2 = 1.0f - (q->x * q->x + q->y * q->y + q->z * q->z);
    q->w = FastSqrt(0.0f > w2 ? 0.0f : w2);
}

// Rotation of clip track `track` at `time`, interpolated between its keys.
void fn_800929C0(AnimEntry* e, int track, Quat* out, float time) {
    AnimTrackInfo* info = &e->tracks[track];
    AnimRotKey* keys = e->rotKeys + info->rotFirst;
    int count = info->rotCount;
    float t = 0.0f > time ? 0.0f : time;
    int i;
    for (i = 0; i < count && t > (float)keys[i].time; i++) {
    }
    if (i == count) {
        AnimRotUnpack(out, &e->rots[keys[i - 1].index]);
    } else if (t == (float)keys[i].time) {
        AnimRotUnpack(out, &e->rots[keys[i].index]);
    } else {
        Quat from;
        Quat to;
        AnimRotUnpack(&from, &e->rots[keys[i - 1].index]);
        AnimRotUnpack(&to, &e->rots[keys[i].index]);
        float ratio = ClampF((t - (float)keys[i - 1].time) / (float)(keys[i].time - keys[i - 1].time), 0.0f, 1.0f);
        C_QUATSlerp(&from, &to, out, ratio);
    }
}
// Position of clip track `track` at `time`, interpolated between its keys.
void fn_80092E88(AnimEntry* e, int track, Vec3* out, float time) {
    AnimTrackInfo* info = &e->tracks[track];
    AnimRotKey* keys = e->rotKeys + info->posFirst;
    int count = info->posCount;
    float t = 0.0f > time ? 0.0f : time;
    int i;
    for (i = 0; i < count && t > (float)keys[i].time; i++) {
    }
    if (i == count) {
        const Vec3* p = &e->positions[keys[i - 1].index];
        out->x = p->x;
        out->y = p->y;
        out->z = p->z;
    } else if (t == (float)keys[i].time) {
        const Vec3* p = &e->positions[keys[i].index];
        out->x = p->x;
        out->y = p->y;
        out->z = p->z;
    } else {
        const Vec3* from = &e->positions[keys[i - 1].index];
        const Vec3* to = &e->positions[keys[i].index];
        float ratio = ClampF((t - (float)keys[i - 1].time) / (float)(keys[i].time - keys[i - 1].time), 0.0f, 1.0f);
        float inv = 1.0f - ratio;
        float x = from->x * inv + to->x * ratio;
        float y = from->y * inv + to->y * ratio;
        float z = from->z * inv + to->z * ratio;
        out->x = x;
        out->y = y;
        out->z = z;
    }
}
//@@8009305C
// Sums the sizes of all animations (total, and loaded ones of type 1 or 4).
extern "C" void fn_8009305C(int* loaded, int* total);
void fn_8009305C(int* loaded, int* total) {
    AnimTable* t = lbl_804D4718;
    int sumLoaded = 0;
    int sumTotal = 0;
    if (t != 0) {
        int i;
        for (i = 0; i < t->count; i++) {
            AnimEntry* e = &t->entries[i];
            sumTotal += e->size;
            if (e->type == 1 || e->type == 4) {
                sumLoaded += e->size;
            }
        }
    }
    if (loaded != 0) *loaded = sumLoaded;
    if (total != 0) *total = sumTotal;
}
//@@end
//@@800930D0
// Requests a stream load for every animation in state 2.
extern "C" void fn_80093250(int, void*, void*);
extern "C" void fn_800930D0();
void fn_800930D0() {
    int i;
    if (lbl_804D471C != 0 && lbl_804D2A48 != 0) {
        lbl_804D471C = 0;
        for (i = 0; i < lbl_804D4718->count; i++) {
            AnimEntry* e = &lbl_804D4718->entries[i];
            if (e->type == 2) {
                e->type = 1;
                StreamRead(7, (StreamEntry*)e, fn_80093250, e);
            }
        }
    }
}
//@@end
// Zeroes the eight pointers into an entry's clip data. Retail repeats this block, null check included, in
// fn_80093180, fn_80093250 (three times) and, through fn_80093180, fn_80093710.
static inline void AnimEntryClearData(AnimEntry* e) {
    if (e != 0) {
        int k;
        for (k = 0; k < 8; k++) ((int*)&e->data)[k] = 0;
    }
}
//@@80093180
// Frees the data of every animation in state 3; flags a retry when one has none.
extern "C" void fn_80093180();
void fn_80093180() {
    int i;
    if (lbl_804D4720 != 0 && lbl_804D2A48 != 0) {
        lbl_804D4720 = 0;
        for (i = 0; i < lbl_804D4718->count; i++) {
            AnimEntry* e = &lbl_804D4718->entries[i];
            if (e->type == 3) {
                if (e->data != 0) {
                    void* data;
                    e->type = 0;
                    data = e->data;
                    AnimEntryClearData(e);
                    StreamFree(data);
                } else {
                    lbl_804D4720 = 1;
                }
            }
        }
    }
}
//@@end
extern "C" int fn_8009352C(AnimEntry* e, u8* data, int size, int unused);

// Stream callback of an animation: status > 0 with the loaded data, < 0 while the block is being cleared,
// 0 when the load failed.
void fn_80093250(int status, void* data, void* arg) {
    AnimEntry* e = (AnimEntry*)arg;
    if (status > 0) {
        if (data != 0) {
            fn_8009352C(e, (u8*)data, e->size, 0);
        } else {
            AnimEntryClearData(e);
        }
    } else if (status < 0) {
        int r = GunBlockClear8017BD20(e);
        if (r == 2 || r == 1) {
            if (e->data == 0) {
                StreamRead(7, (StreamEntry*)e, fn_80093250, e);
            }
            e->type = 1;
        } else {
            AnimEntryClearData(e);
        }
    } else {
        GunBlockClear8017BCD0(e);
        AnimEntryClearData(e);
    }
}

// Aborts animation i (variant A).
void AnimAbortA(int i) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        lbl_804D4720 = 1;
        GunStateAbort8017BB74(&t->entries[i]);
    }
}

// Aborts animation i (variant B).
void AnimAbortB(int i) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        lbl_804D471C = 1;
        GunStateAbort8017BB98(&t->entries[i]);
    }
}

// Ticks animation i's timer.
void AnimUnref(int i) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        lbl_804D4720 = 1;
        GunStateTimerTick8017BAD0(&t->entries[i]);
    }
}

// Sets animation i's byte at +2 and steps it.
extern "C" void fn_80093478(int i, u8 flag);
void fn_80093478(int i, u8 flag) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        lbl_804D471C = 1;
        AnimEntry* e = &t->entries[i];
        e->flag = flag;
        GunStateStep8017BBBC(e);
    }
}

// Starts animation i and clears its byte at +2.
void AnimRef(int i) {
    AnimTable* t = lbl_804D4718;
    if (t != 0 && i >= 0 && i < t->count) {
        lbl_804D471C = 1;
        AnimEntry* e = &t->entries[i];
        e->flag = 0;
        GunStateStep8017BBBC(e);
    }
}

// Retail repeats this check for each of the clip's eight arrays (an inlined helper).
static inline u8* AnimChunk(u8* data, int size, int bytes) {
    bool ok = false;
    if (size > 0 && bytes > 0) {
        ok = true;
    }
    return ok ? data : 0;
}

// Points the entry's arrays into the loaded clip data.
int fn_8009352C(AnimEntry* e, u8* data, int size, int unused) {
    int bytes = e->unk40 * sizeof(AnimKey);
    e->data = (AnimKey*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->unk42 * sizeof(AnimTrackInfo);
    e->tracks = (AnimTrackInfo*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->unk48 * 4;
    e->rotKeys = (AnimRotKey*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->unk44 * 0xC;
    e->positions = (Vec3*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = (e->unk46 * 6 + 3) & ~3;
    e->rots = (AnimRot*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->numNodes * 4;
    e->nodes = (int*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->unk4C * 4;
    e->eventNames = (u32*)AnimChunk(data, size, bytes);
    size -= bytes;
    data += bytes;
    bytes = e->visBytes;
    e->visData = AnimChunk(data, size, bytes);
    return 1;
}
// Shuts the animation system down: finishes every stream entry, frees the clips and the record sets.
extern "C" void fn_80093710();
void fn_80093710() {
    lbl_804D4720 = 1;
    for (int i = 0; i < lbl_804D4718->count; i++) {
        GunStateFinish8017BC5C(&lbl_804D4718->entries[i]);
    }
    fn_80093180();
    if (lbl_804D4724 != 0) {
        for (int j = 0; j < 300; j++) {
            AnimRecordArray* items = &lbl_804D4724[j].items;
            AnimItem* first = items->Begin();
            AnimItem* last = items->End();
            items->Erase((char*)first, (last - first) * sizeof(AnimItem));
            lbl_804D4724[j].items.~AnimRecordArray();
        }
        VFree(lbl_804D4724);
        lbl_804D4724 = 0;
    }
    lbl_804D4718 = 0;
}

// Empty hook.
extern "C" void fn_800938C0();
void fn_800938C0() {}

//@@800938C4
// Allocates the 300 record sets and registers the animation table loader (file type 7).
typedef int (*FileHandlerFn)(void*, int, void*);
void FileAddHandler(int type, FileHandlerFn fn, void* ctx);
extern "C" int fn_80093990(void* data, int size);

extern "C" int fn_800938C4();
int fn_800938C4() {
    int i;

    lbl_804D4724 = (AnimRecSet*)VAlloc(300 * sizeof(AnimRecSet));
    if (lbl_804D4724 == 0) {
        return 0;
    }
    for (i = 0; i < 300; i++) {
        new (&lbl_804D4724[i]) AnimRecSet;
    }
    FileAddHandler(7, (FileHandlerFn)fn_80093990, 0);
    return 1;
}
//@@end
//@@80093990
// Installs the animation table file (magic 50); the entries follow the 16-byte header.
extern "C" int fn_80093990(void* data, int size);
int fn_80093990(void* data, int size) {
    bool ok;
    lbl_804D4718 = (size > 0) ? (AnimTable*)data : 0;
    if (lbl_804D4718->magic != 50) {
        lbl_804D4718 = 0;
        return 0;
    }
    ok = false;
    if (size - 16 > 0 && lbl_804D4718->count * sizeof(AnimEntry) != 0) {
        ok = true;
    }
    lbl_804D4718->entries = ok ? (AnimEntry*)((u8*)data + 16) : 0;
    return 1;
}
//@@end
