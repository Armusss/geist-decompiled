// u_800C99E8.cpp (0x800C99E8-0x800CF2E0): actor movement / physics helpers with two Buffer-derived list classes
// (vtables .data 0x8039B8B8 / 0x8039B8D8, element hooks 0x800CF1F0..0x800CF2C0 emitted last as template
// copies), split from the old u_800C5028 range.
// Boundary evidence: own .sdata2 pool 0x804D6F30-0x804D6FE8 (1.0f and int-to-float double duplicated from
// the previous file); it calls the camera getter fn_800C5E6C (8 bytes) out of line. End: the list classes'
// inline virtuals end at 0x800CF2E0; the next file's pool starts at 0x804D6FE8 with its own 0.0f.
// Data: .data 0x8039B7A0-0x8039B8F8, .rodata 0x80344B88-0x80344BA0, .sbss 0x804D48F8-0x804D4900.
// Names are descriptive guesses; unmatched against retail unless noted.

typedef unsigned long u32;
typedef signed long s32;
typedef unsigned char u8;

#include "game/string.h"
#include "game/bufarray.h"

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void qsort(void* base, unsigned long n, unsigned long size, int (*cmp)(const void*, const void*));
void fn_80026660(int msg, void* handler, int arg);
void fn_800933D0(int anim);
void fn_8009337C(int anim);
int fn_80084540(int to, int msg, void* data, void* result);
}
void AnimUnref(int anim);
void AnimRef(int anim);

struct Owner;
struct ZoneList;
int OwnerId(Owner* owner);
void TalkPlay(void* owner, int id);
int HasCondition(void* set, int i);
void* FollowGetTargetObj(void* set);
int MemFlagIsSet(void* set, int i);
void ConditionSetBit(void* set, int i, int v);
extern "C" {
void fn_800E1098(float* out, float* in, float length);
float fn_800E1020(float* v);
void fn_8016D4EC(float* out, float* in);
}
void ZoneWalkNodes(ZoneList* list, u32 (*cb)(u32, u32, float, int), int data);
extern "C" {
int SendMsg(int target, int msg, void* data);
void fn_8001EAF8(void* pos, int radius, int (*fn)(), void* data, int a);
int fn_800B26B8(void* owner);
}

// Reply to message 0x400 (as game/msg.h).
struct Msg400 {
    void* actor;  // 0x00
    int ownerId;  // 0x04
    int unk08;    // 0x08
    int state;    // 0x0C
    float f10;    // 0x10
    float f14;    // 0x14
    int flags;    // 0x18
    int unk1C;    // 0x1C
};

// An actor seen by the movement code (only the id is read here).
struct MoveTarget {
    u8 pad00[0x38];
    u32 id;  // 0x38
};

// The moving owner (only the fields read here).
struct MoveLink {
    u8 pad00[0x48];
    int node;          // 0x48
};

struct MoveOwner {
    u8 pad000[0x24];
    int pos[3];        // 0x024
    u8 pad030[0x8];
    int id;            // 0x038
    u8 pad03C[0x48];
    float x84;         // 0x084
    float y88;         // 0x088
    u8 pad08C[0x40];
    int model;         // 0x0CC
    int boneCount;     // 0x0D0
    u8 pad0D4[0x14];
    struct MoveLink* link;  // 0x0E8
    u8 pad0EC[0x4];
    void* bones;       // 0x0F0: boneCount 0x1C-byte poses
    u8 pad0F4[0x14C];
    float vel[3];      // 0x240
    float dir[3];      // 0x24C
    u8 pad258[0x18];
    u8 cond270[0x18];  // 0x270: condition bits
    u8 pad288[0x370];
    struct PoseSnapList* snaps; // 0x5F8: saved poses
    u8 pad5FC[0x5C];
    u8 zones[0x10];    // 0x658: zone list
    u8 pad668[0x2A0];
    u32 kind908;       // 0x908: compared against `known` of the other actor
    BufferArray<u32>* known;  // 0x90C: list of hashes
    u8 pad910[0xC];
    float snapRate;    // 0x91C
};

// A record whose integer position sits at +0x30.
struct PosRecord {
    u8 pad00[0x30];
    int x, y, z;  // 0x30
};


// A saved pose: a VAlloc'd copy of the owner's bone poses and two frame bytes (8 bytes).
struct PoseSnap {
    void* bones;  // 0x00
    u8 frameA;    // 0x04
    u8 frameB;    // 0x05
};

// The owner's saved-pose list: vtables 0x8039B8B8 (BufferArray<PoseSnap>, destructor 0x800C9CD4) and 0x8039B8D8
// (this class, destructor 0x800C9BF0), created with `new` and released with `delete`. Name is a guess.
struct PoseSnapList : public BufferArray<PoseSnap> {
    PoseSnapList() {}
    virtual ~PoseSnapList() {}
};

extern "C" float fn_802A2080(void);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
static PoseSnap sEmptySnap;    // 0x804D48F8: the value new list entries start from

struct Bone;
struct Mtx34;
u8* ModelAnimate(int model, char* name, int frame);
extern "C" int fn_800390D8(int handle, int index);
extern "C" Mtx34* fn_8003A1F0(int model, Bone* pose, u8* map);
extern "C" void fn_8003F15C(int handle, Mtx34* mtx, int count, int arg, int* desc, float alpha);
int VarFindInt(u32 group, u32 obj, u32 name);
extern "C" int fn_80049940();
extern "C" int fn_800B4C50(float value, float radius, float* pos, int actor, int priority, u32 flags);
extern "C" int fn_8016F120(int sound, int* pos);

//@@800C99E8
// Keeps up to three saved poses: the wanted count follows the frame time scaled into [lo, hi]; the oldest
// poses are freed down to one less than it, then the current bone poses are saved with the two frame bytes.
extern "C" void fn_800C99E8(MoveOwner* o, u8 frameA, u8 frameB, int lo, int hi, float span) {
    int count;

    if (o->snaps != 0) {
        float t = o->snapRate * fn_802A2080();
        int n = lo + (int)((t - 1.0f) / span * (float)(hi - lo));
        count = n < 0 ? 0 : (n > 3 ? 3 : n);
        int keep = count - 1;
        while (o->snaps->Count() > (u32)(keep < 0 ? 0 : keep)) {
            VFree(o->snaps->Begin()->bones);
            o->snaps->Erase((char*)o->snaps->Begin(), sizeof(PoseSnap));
        }
        if (count != 0) {
            PoseSnap snap = sEmptySnap;
            *(PoseSnap*)o->snaps->Insert((char*)o->snaps->End(), sizeof(PoseSnap)) = snap;
            PoseSnap* last = o->snaps->End() - 1;
            last->bones = VAlloc(o->boneCount * 0x1C);
            memcpy(last->bones, o->bones, o->boneCount * 0x1C);
            last->frameA = frameA;
            last->frameB = frameB;
        }
    }
}
//@@end
//@@800C9B68
// Frees the owner's saved poses and the list.
extern "C" void fn_800C9B68(MoveOwner* o) {
    if (o->snaps != 0) {
        while (o->snaps->Count() != 0) {
            VFree(o->snaps->Begin()->bones);
            o->snaps->Erase((char*)o->snaps->Begin(), sizeof(PoseSnap));
        }
        delete o->snaps;
        o->snaps = 0;
    }
}
//@@end
// 0x800C9BF0: ~PoseSnapList.
//@@800C9C68
// Creates the owner's saved-pose list.
extern "C" void fn_800C9C68(MoveOwner* o) {
    if (o->snaps == 0) {
        o->snaps = new PoseSnapList;
    }
}
//@@end
// 0x800C9CD4: ~BufferArray<PoseSnap>.
// Draws the saved poses as fading copies of the owner's model; the alpha runs from each pose's first frame
// byte to its second across the list.
extern "C" void fn_800C9D3C(MoveOwner* o) {
    if (o->snaps != 0) {
        int handle = fn_800390D8(o->model, o->link->node);
        u8* map = ModelAnimate(o->model, 0, 0);
        int i;

        for (i = 0; i < o->snaps->Count(); i++) {
            PoseSnap* s = &(*o->snaps)[i];
            Mtx34* mtx = fn_8003A1F0(handle, (Bone*)s->bones, map);
            float t = (float)i / (float)o->snaps->Count();
            float alpha = (t * (s->frameB - s->frameA) + s->frameA) / 255.0f;
            int desc[15];

            memset(desc, 0, sizeof(desc));
            desc[0] = 0x4000;
            fn_8003F15C(handle, mtx, o->boneCount, 0, desc, alpha);
        }
    }
}
// Plays talk line 6 when a ghost-type actor (id class 0x13) in state 1 is within 8000 units of the owner's
// zone nodes, else line 5.
extern "C" u32 fn_800C9F48(u32 unused, u32 node, float distSq, int data);
extern "C" int fn_800C9ED0(MoveOwner* o) {
    int found = 0;
    ZoneWalkNodes((ZoneList*)o->zones, fn_800C9F48, (int)&found);
    if (found != 0) {
        TalkPlay((void*)OwnerId((Owner*)o), 6);
    } else {
        TalkPlay((void*)OwnerId((Owner*)o), 5);
    }
    return 1;
}
extern "C" u32 fn_800C9F48(u32 unused, u32 node, float distSq, int data) {
    Msg400 q;
    if ((int)(((MoveTarget*)node)->id >> 24) == 0x13 && distSq < 6.4e7f &&
        SendMsg(((MoveTarget*)node)->id, 0x400, &q) != 0 && q.state == 1) {
        *(int*)data = 1;
        return 1;
    }
    return 1;
}
// Counts nearby actors (fn_800CA080 per actor in range) and plays talk line 0-3 by result and slot mode.
struct NearCount {
    MoveOwner* self;  // 0x00
    int arg;          // 0x04
    int count;        // 0x08
};
extern "C" int fn_800CA080();
extern "C" int fn_800C9FC0(MoveOwner* self, int arg, float radius) {
    NearCount ctx;
    int mode;
    ctx.self = self;
    ctx.arg = arg;
    ctx.count = 0;
    fn_8001EAF8(self->pos, (int)radius, fn_800CA080, &ctx, 0);
    mode = fn_800B26B8(self);
    if (ctx.count > 0) {
        if (mode == 3) {
            TalkPlay((void*)self->id, 3);
        } else {
            TalkPlay((void*)self->id, 1);
        }
    } else if (mode == 3) {
        TalkPlay((void*)self->id, 2);
    } else {
        TalkPlay((void*)self->id, 0);
    }
    return ctx.count;
}
// TODO (not drafted yet, 0x130 bytes at 0x800CA080)
// fn_800CA080
// TODO (not drafted yet, 0x998 bytes at 0x800CA1B0)
// fn_800CA1B0
// Walks the zone nodes against the line through the owner's (x84, y88) and the point `p`
// (y = slope * x + offset); fn_800CABE8 clears `result` on a hit.
struct LineCtx {
    float slope;      // 0x00
    float offset;     // 0x04
    MoveOwner* self;  // 0x08
    int result;       // 0x0C
};
extern "C" u32 fn_800CABE8(u32 unused, u32 node, float distSq, int data);
extern "C" int fn_800CAB48(MoveOwner* o, int* p) {
    LineCtx ctx;
    ctx.result = 1;
    ctx.self = o;
    ctx.slope = (p[1] - o->y88) / (p[0] - o->x84);
    ctx.offset = o->y88 - ctx.slope * o->x84;
    ZoneWalkNodes((ZoneList*)o->zones, fn_800CABE8, (int)&ctx);
    return ctx.result;
}
// The point a follower is heading for (integer position at +0x24).
struct FollowPoint {
    u8 pad00[0x24];
    int x;  // 0x24
    int y;  // 0x28
};

// Zone-node callback of fn_800CAB48: clears ctx->result when the node's own line (from its (x84, y88) to
// its follow target) crosses the caller's line between the two points.
extern "C" u32 fn_800CABE8(u32 unused, u32 node, float distSq, int data) {
    MoveOwner* o = (MoveOwner*)node;
    LineCtx* ctx = (LineCtx*)data;
    FollowPoint* t = (FollowPoint*)FollowGetTargetObj(o->cond270);
    float slope;
    float d;
    float b;
    float x;
    if (t == 0)
        return 1;
    slope = (t->y - o->y88) / (t->x - o->x84);
    b = o->y88 - slope * o->x84;
    d = ctx->slope - slope;
    if (d < 1.1920929e-7f)
        return 1;
    x = (b - ctx->offset) / d;
    if ((x > o->x84 && x > t->x) || (x < o->x84 && x < t->x))
        return 1;
    ctx->result = 0;
    return 0;
}
// Optionally stops the owner (velocity length 0, clears bits 0x27/0x28); while bit 0x27 is set and the owner
// is free, turns the velocity onto the facing direction keeping its speed.
extern "C" void fn_800CAD0C(MoveOwner* o, u8 stop) {
    if (stop) {
        fn_800E1098(o->vel, o->vel, 0.0f);
        ConditionSetBit(o->cond270, 0x27, 0);
        ConditionSetBit(o->cond270, 0x28, 0);
    }
    if (HasCondition(o->cond270, 0) == 0 && MemFlagIsSet(o->cond270, 4) == 0 && HasCondition(o->cond270, 0x27) != 0) {
        float speed = fn_800E1020(o->vel);
        fn_8016D4EC(o->vel, o->dir);
        fn_800E1098(o->vel, o->vel, speed);
    }
}
// TODO (not drafted yet, 0xADC bytes at 0x800CADE0)
// fn_800CADE0
// Ambient sound of a move kind: the message id of the kind, its variable and the radius it is heard in.
struct MoveSoundDef {
    int kind;      // 0x00
    u32 name;      // 0x04
    float radius;  // 0x08
};

static MoveSoundDef sMoveSounds[11] = {
    {0x81, 0x760F24CB, 1000.0f}, {0x82, 0x00200587, 2000.0f}, {0x83, 0x7DCA7307, 3000.0f},
    {0x84, 0x00267765, 3000.0f}, {0x85, 0x871F673D, 3000.0f}, {0x86, 0x00014479, 5000.0f},
    {0x87, 0x6CDB0AA0, 5000.0f}, {0x88, 0xA97D71EE, 5000.0f}, {0x89, 0x0028BEAD, 4000.0f},
    {0x8A, 0x04E8CCF7, 5000.0f}, {0x8B, 0x040C0F5C, 4000.0f},
};

// The variables of an owner's sounds.
struct MoveSoundVars {
    u8 pad000[0x10C];
    u32 var[0x20];  // 0x10C
};

// Plays the sound of a move at the owner's position (mode 1-3 picks the variable set) and, for class 2 owners,
// reports it as a sound target.
extern "C" int fn_800CB8BC(MoveOwner* o, MoveSoundVars* vars, u8 kind, int mode) {
    int sound;
    int slot;

    switch (mode) {
    case 1:
        slot = 0x12;
        break;
    case 2:
        slot = 0x13;
        break;
    case 3:
        slot = 0x14;
        break;
    default:
        return -1;
    }

    float radius = 0.0f;
    sound = -1;
    if (fn_80049940() == 0) {
        int i;
        for (i = 0; i < 11; i++) {
            if (kind == sMoveSounds[i].kind) {
                sound = VarFindInt(0x7982059C, vars->var[slot], sMoveSounds[i].name);
                radius = sMoveSounds[i].radius;
                break;
            }
        }
    }
    if (sound == -1) {
        sound = VarFindInt(0x7982059C, vars->var[slot], sMoveSounds[3].name);
        radius = sMoveSounds[0].radius;
    }
    if (fn_80049940() != 0 && (int)((u32)o->id >> 24) == 2) {
        float pos[3];

        pos[0] = o->pos[0];
        pos[1] = o->pos[1];
        pos[2] = o->pos[2];
        fn_800B4C50(101.0f, radius, pos, o->id, 3, 0);
    }
    return fn_8016F120(sound, o->pos);
}
// TODO (not drafted yet, 0x650 bytes at 0x800CBAA0)
// fn_800CBAA0
// TODO (not drafted yet, 0x12C bytes at 0x800CC0F0)
// fn_800CC0F0
// True for the fourteen kinds (hash at the kind record's start) this check accepts.
struct MoveKindOwner {
    u8 pad00[0xC4];
    u32* kind;  // 0xC4
};
extern "C" int fn_800CC21C(MoveKindOwner* o) {
    u32 k = *o->kind;
    if (k == 0x11BAC ||
        k == 0x1091C ||
        k == 0xA7F71344 ||
        k == 0x04624485 ||
        k == 0x13C05 ||
        k == 0xFFF5 ||
        k == 0x04A86D09 ||
        k == 0x8FA05C1A ||
        k == 0xF63E7769 ||
        k == 0x745A81AE ||
        k == 0x8FA80B9E ||
        k == 0x0BE90C1A ||
        k == 0x80F3B697 ||
        k == 0x8C3E2D96) {
        return 1;
    }
    return 0;
}
extern "C" void fn_800CC308(int a, int b, int c, int d, int e);
extern "C" void fn_800CC2D0(int a, int c, int d, int e) {
    fn_800CC308(a, 0, c, d, e);
}
// TODO (not drafted yet, 0x5C4 bytes at 0x800CC308)
// fn_800CC308
// An actor with its message handler at +0x30.
struct MsgActor {
    u8 pad00[0x30];
    int (*msg)(int msg, void* data);  // 0x30
    u8 pad34[4];
    u32 id;                           // 0x38
};

// Ray-hit callback (same shape as u_80150300's fn_80153A64, without the flag check): out = hit id,
// surface word and the hit actor's owner id (-1 when the hit has no actor); ghosts and class 2 are skipped.
extern "C" int fn_800CC8CC(int* hit, int* out) {
    Msg400 q;
    MsgActor* a = (MsgActor*)hit[0];
    int type;
    if (a != 0) {
        q.actor = a;
        ((MsgActor*)q.actor)->msg(0x400, &q);
        type = (int)(((MsgActor*)hit[0])->id >> 24);
        if (type == 0x13 || type == 2) {
            return 0;
        }
        out[0] = hit[0xE];
        out[1] = hit[3];
        out[2] = q.ownerId;
        return 1;
    } else {
        out[0] = hit[0xE];
        out[1] = hit[3];
        out[2] = -1;
        return 1;
    }
}
// TODO (not drafted yet, 0x104 bytes at 0x800CC984)
// fn_800CC984
// TODO (not drafted yet, 0x560 bytes at 0x800CCA88)
// fn_800CCA88
// TODO (not drafted yet, 0x5D0 bytes at 0x800CCFE8)
// fn_800CCFE8
// Copies the actor's integer position (+0x30) out.
extern "C" int fn_800CD5B8(PosRecord* t, int* out) {
    out[0] = t->x;
    out[1] = t->y;
    out[2] = t->z;
    return 1;
}
// TODO (not drafted yet, 0x608 bytes at 0x800CD5D8)
// fn_800CD5D8
// TODO (not drafted yet, 0x130 bytes at 0x800CDBE0)
// fn_800CDBE0
// TODO (not drafted yet, 0x618 bytes at 0x800CDD10)
// fn_800CDD10
// TODO (not drafted yet, 0x210 bytes at 0x800CE328)
// fn_800CE328
// TODO (not drafted yet, 0x224 bytes at 0x800CE538)
// fn_800CE538
// TODO (not drafted yet, 0x210 bytes at 0x800CE75C)
// fn_800CE75C
// TODO (not drafted yet, 0x218 bytes at 0x800CE96C)
// fn_800CE96C
// TODO (not drafted yet, 0x148 bytes at 0x800CEB84)
// fn_800CEB84
// TODO (not drafted yet, 0x13C bytes at 0x800CECCC)
// fn_800CECCC
// Whether actor `id` answers message 0x400 as a valid target: ghosts (0x13) and class 2 must be flagged
// active and in a nonzero state, and a ghost must not have condition 0xB.
extern "C" int fn_800CEE08(void* self, u32 id) {
    Msg400 q;
    memset(&q, 0, sizeof(q));
    if (SendMsg(id, 0x400, &q) == 0 || q.actor == 0)
        return 0;
    // Type test written at each use (user-approved 2026-12-12): the file writes it inline elsewhere too (an original
    // idiom/macro); a local swaps r3/r4.
    if (((int)(id >> 24) == 0x13 || (int)(id >> 24) == 2) && (!(q.flags & 1) || q.state == 0))
        return 0;
    if ((int)(id >> 24) == 0x13 && HasCondition((u8*)q.actor + 0x270, 0xB) != 0)
        return 0;
    return 1;
}
// TODO (not drafted yet, 0x19C bytes at 0x800CEEC8)
// fn_800CEEC8
// TODO (not drafted yet, 0x18C bytes at 0x800CF064)
// fn_800CF064
// 0x800CF1F0-0x800CF2E0: the pose array's template copies (Commit, Append, GetAlignment, element loops).
