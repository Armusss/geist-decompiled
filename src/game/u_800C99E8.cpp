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

#include "game/types.h"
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
void ZoneWalkNodes(ZoneList* list, int (*cb)(u32, u32, float, int), int data);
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
    u8 pad00[0x18];
    int host;          // 0x18: draw handle used inside a host
    u8 pad1C[0x2C];
    int node;          // 0x48
};
struct MovePlayer {
    u8 pad0000[0x26E4];
    struct MoveOwner* host;  // 0x26E4
};
struct MoveData {
    u8 pad00[0x14];
    int height;        // 0x14
};
struct MoveName {
    u8 pad00[0x10];
    u32 model;         // 0x10: asset name
};

// One behaviour slot of an owner (0x28 bytes; u_800B1834's OwnerSlot).
struct MoveSlot {
    u32 flags;      // 0x00
    float unk04;
    float timer;    // 0x08
    int unk0C;
    int state;
    int unk14;
    int actorId;    // 0x18
    float pos[3];
};
// One bone pose of an owner (0x1C bytes).
struct MoveBone {
    Quat rot;  // 0x00
    Vec3 pos;  // 0x10
};

// The kind record of an owner (only the fields read here).
struct MoveKind {
    u32 hash;          // 0x00
    u8 pad04[0xBC];
    float turnRate;    // 0xC0
    u8 pad0C4[0x18];
    float followDist;  // 0xDC: length of fn_800CDBE0's steering vector
    u8 pad0E0[0x4];
    float leap[1];     // 0xE4: vertical leap speed per state288 (name is a guess)
};

struct MoveOwner {
    u8 pad000[0x24];
    int pos[3];        // 0x024
    u8 pad030[0x8];
    int id;            // 0x038
    u8 pad03C[0x4];
    struct MoveData* data40;  // 0x040
    u8 pad044[0x8];
    u32 flags4C;       // 0x04C
    int skip50;        // 0x050: handed to fn_8001F718
    u8 pad054[0x30];
    float x84;         // 0x084
    float y88;         // 0x088
    float z8C;         // 0x08C: (x84, y88, z8C) is the position as floats
    u8 pad090[0x2C];
    int height;        // 0x0BC
    u8 pad0C0[0x4];
    struct MoveKind* kind;  // 0x0C4
    struct MoveName* name;  // 0x0C8
    int model;         // 0x0CC
    int boneCount;     // 0x0D0
    u8 pad0D4[0xC];
    int boneName;      // 0x0E0
    int node;          // 0x0E4
    struct MoveLink* link;  // 0x0E8
    u8 pad0EC[0x4];
    struct MoveBone* bones;  // 0x0F0: boneCount 0x1C-byte poses
    u8 pad0F4[0x44];
    float time138;     // 0x138: step time in ms
    float timer13C;    // 0x13C
    u8 pad140[0x2C];
    struct MoveSlot slot1;  // 0x16C: behaviour slot 1
    u8 pad194[0xAC];
    float vel[3];      // 0x240
    float dir[3];      // 0x24C
    float aimYaw;      // 0x258: current yaw of the aimed bone chain (degrees)
    u8 pad25C[0x10];
    int type26C;       // 0x26C
    u8 cond270[0x18];  // 0x270: condition bits
    int state288;      // 0x288
    u8 pad28C[0x24];
    float aimYawGoal;  // 0x2B0
    u8 pad2B4[0xC];
    int state2C0;      // 0x2C0
    int unk2C4;        // 0x2C4: handed to fn_800BB218
    u8 pad2C8[0x330];
    struct PoseSnapList* snaps; // 0x5F8: saved poses
    u8 pad5FC[0x8];
    int (*callback)(MoveOwner* o, int actor);  // 0x604
    u8 pad608[0x50];
    u8 zones[0x10];    // 0x658: zone list
    u8 pad668[0x22C];
    u8 block894[0x64];  // 0x894: flag block read by fn_80162940
    int state8F8;      // 0x8F8
    float time8FC;     // 0x8FC
    float radius900;   // 0x900
    u8 pad904[0x4];
    u32 kind908;       // 0x908: compared against `known` of the other actor
    BufferArray<u32>* known;  // 0x90C: list of hashes
    u8 pad910[0x8];
    float floor918;    // 0x918: cached ground height (-999999: none)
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
float __fabsf(float x);
extern "C" void PSQUATMultiply(const Quat* p, const Quat* q, Quat* pq);
void QuatRotateVec(Vec3* out, const float* q, const Vec3* v);
void BoneSetMatrix(void* bone, Mtx34* m);
void BoneGetMatrix(Mtx34* m, void* bone);
void MtxGetEuler(Vec3* rot, const Mtx34* m);
void EulerNormalize(Vec3* in, Vec3* out);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_800A039C(Quat* out, Vec3* axis, float angle);
extern "C" Vec3 lbl_8039B8AC;  // .data: (0, 0, 1)
static PoseSnap sEmptySnap;    // 0x804D48F8: the value new list entries start from

struct Bone;
struct Mtx34;
u8* ModelAnimate(int model, char* name, int frame);
struct Actor;
struct GroundHit;
extern "C" int fn_800390D8(int handle, int index);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
int WeatherGetTypeId(int view, int index);
void ModelNodeSetup(int handle, int texture, int value, int children);
int ModelFindBone(int model, int name);
int Rand();
void Mtx34SetTranslation(Mtx34* m, const Vec3* v);
int Fn80080FA8();
float GfxOwnerBrightness(u32 id);
int ActorPlayAnim(int actor, u32 anim, int arg);
Actor* GetPlayer();
int PlayerInHost(Actor* actor);
int ActorVisibleFlag(Actor* actor);
int AssetFind(u32 group, u32 name);
extern int lbl_804D4084;
extern "C" {
int fn_80158AFC(int owner, void* data);
int fn_800AFD48(MoveOwner* o, int* state, int arg);
int fn_800C5E6C();
int fn_80162940(void* flags, int mask);
int fn_800BA84C(int index);
int fn_80049660(Actor* actor);
int fn_800BA7FC(int index);
void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
int fn_80212730(u32 id);
void fn_80212814(int id, int other, int a, int b, int c, int d);
void fn_8021284C(int id);
int fn_80019A04();
int fn_8001F928(MoveOwner* o, IVec3* seg, u32 mask, int (*filter)(int*, int*), GroundHit* out);
int fn_8001F718(MoveOwner* o, IVec3* seg, u32 mask, int* skip, int (*filter)(int*, int*), GroundHit* out);
void fn_80009170(IVec3* a, IVec3* b, int r, int g, int blue);
int fn_800CC8CC(int* hit, int* out);
int rand();
void fn_8009F63C(Mtx34* out, MoveOwner* o);
void fn_8009F44C(IVec3* out, const Mtx34* m, const IVec3* in);
int fn_800BB218(MoveOwner* o, u32 mask, void* pos, float* point, MoveOwner* self, float* dist,
                void* a, void* b, float radius);
int fn_800BAF40(MoveOwner* o);
int fn_800BF2D0(Vec3* pos);
void fn_800BC5A8(MoveOwner* o, Vec3* point);
void fn_800E0E9C(IVec3* out, IVec3* in, int length);
void fn_800BB8B8(MoveOwner* o, Vec3* out);
void fn_800BAFF8(float frac, float length, MoveOwner* o, Vec3* step, int cell, int side, Vec3* target);
void fn_800BAF78(Vec3* out, u32 mask, int cell, int side);
}
float __fabsf(float x);
int NeoAgentIsCurrent(int value);
extern "C" float fn_800A109C(float x);
void BitClear(u32* bits, int bit);
struct Owner;
void OwnerUpdateSlots(Owner* owner);
int OwnerExpireAnimActors(void* actor);
extern "C" {
void fn_800B2E34(void* owner, int a, int b);
void fn_800B3164(void* owner, int a, int b);
int fn_800B42E0(float* pos, int actor, int priority, u32 flags, float value);
}
int ZoneFindNearestHit(void* owner, Vec3* from, Vec3* to, float* t, int* hit, float* radius, int skip);
void ConditionUpdateBit(void* set, int bit, int value);
void OwnerValue(Owner* owner, Vec3* out);
extern "C" Mtx34* fn_8003A1F0(int model, Bone* pose, u8* map);
extern "C" void fn_8003F15C(int handle, Mtx34* mtx, int count, float* root, int* desc, float alpha);
int VarFindInt(u32 group, u32 obj, u32 name);
extern "C" int fn_80049940();
extern "C" int fn_800B4C50(float* pos, int actor, int priority, u32 flags, float value, float radius);
extern "C" int fn_8016F120(int sound, int* pos);

// The larger of two ints (retail: srawi/andc on a copy of the argument).
static inline int MaxI(int a, int b) { return a < b ? b : a; }

// Clamps of a step to the remaining angle (retail compares the argument registers directly, without a copy).
static inline float MinF(float a, float b) { return a < b ? a : b; }
static inline float MaxF(float a, float b) { return a > b ? a : b; }

//@@800C99E8
// Keeps up to three saved poses: the wanted count follows the frame time scaled into [lo, hi]; the oldest
// poses are freed down to one less than it, then the current bone poses are saved with the two frame bytes.
extern "C" void fn_800C99E8(MoveOwner* o, u8 frameA, u8 frameB, int lo, int hi, float span) {
    int count;

    if (o->snaps != 0) {
        float t = o->snapRate * fn_802A2080();
        int n = lo + (int)((t - 1.0f) / span * (float)(hi - lo));
        count = n < 0 ? 0 : (n > 3 ? 3 : n);
        while (o->snaps->Count() > (u32)MaxI(count - 1, 0)) {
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
        u8* map;
        int handle = fn_800390D8(o->model, o->link->node);
        map = ModelAnimate(o->model, 0, 0);
        int i;

        for (i = 0; i < o->snaps->Count(); i++) {
            PoseSnap* s = (PoseSnap*)((char*)o->snaps->Begin() + i * sizeof(PoseSnap));
            Mtx34* mtx = fn_8003A1F0(handle, (Bone*)s->bones, map);
            float alpha = ((s->frameB - s->frameA) * ((float)i / (float)o->snaps->Count()) + s->frameA) / 255.0f;
            int desc[15];

            memset(desc, 0, sizeof(desc));
            desc[0] = 0x4000;
            fn_8003F15C(handle, mtx, o->boneCount, 0, desc, alpha);
        }
    }
}
// Plays talk line 6 when a ghost-type actor (id class 0x13) in state 1 is within 8000 units of the owner's
// zone nodes, else line 5.
extern "C" int fn_800C9F48(u32 unused, u32 node, float distSq, int data);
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
extern "C" int fn_800C9F48(u32 unused, u32 node, float distSq, int data) {
    Msg400 q;
    if ((int)(((MoveTarget*)node)->id >> 24) == 0x13 && distSq < 6.4e7f &&
        SendMsg(((MoveTarget*)node)->id, 0x400, &q) != 0 && q.state == 1) {
        *(int*)data = 1;
        return 1;
    }
    return 1;
}
// Payload of message 0x41E (as NoBot.cpp's QueryMsg, with the answer in `result`).
struct FloorResult {
    String name;
};
struct FloorQuery {
    void* actor;      // 0x00
    u32 hash;         // 0x04
    int unk8;         // 0x08
    FloorResult result;  // 0x0C
};

// As NoBot.cpp's QuerySend (a file-local helper there).
static inline int QuerySend(int* out, int target, u32 hash) {
    FloorQuery m;
    int sent;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    sent = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return sent;
}

// Counts nearby actors (fn_800CA080 per actor in range) and plays talk line 0-3 by result and slot mode.
struct NearCount {
    MoveOwner* self;  // 0x00
    int arg;          // 0x04
    int count;        // 0x08
};
extern "C" int fn_800CA080(void* actor, NearCount* ctx);
extern "C" int fn_800C9FC0(MoveOwner* self, int arg, float radius) {
    NearCount ctx;
    int mode;
    ctx.self = self;
    ctx.arg = arg;
    ctx.count = 0;
    fn_8001EAF8(self->pos, (int)radius, (int (*)())fn_800CA080, &ctx, 0);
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
extern "C" void fn_800B20B8(MoveOwner* o, int actor);

// One actor in range of fn_800C9FC0: unless it is the caller itself, of the caller's kind or shares a flag with it,
// it is told about the actor `arg` stands for.
extern "C" int fn_800CA080(void* actor, NearCount* ctx) {
    MoveOwner* o = (MoveOwner*)actor;
    if (OwnerId((Owner*)o) != -1) {
        Msg400 theirs;
        Msg400 mine;
        int kind;
        if (ctx->arg == o->id) {
            return 1;
        }
        SendMsg(ctx->arg, 0x400, &theirs);
        SendMsg(o->id, 0x400, &mine);
        if (ctx->self->kind908 != 0 && QuerySend(&kind, mine.ownerId, 0x273A5D) != 0 && ctx->self->kind908 != kind
            && kind != 0) {
            return 1;
        }
        if ((theirs.flags & mine.flags) == 0) {
            return 1;
        }
        fn_800B20B8(o, theirs.ownerId);
    }
    return 1;
}
// Conjugate of a unit quaternion. Inline: retail repeats the same block six times in fn_800CA1B0, each copy with
// its own element pointer.
static inline void QuatConjugate(Quat* out, const Quat* in) {
    out->x = -in->x;
    out->y = -in->y;
    out->z = -in->z;
    out->w = in->w;
}

// Turn the bone chain `base`..`tip` of an owner in yaw towards `target` (or back to the pose given by `root`),
// at 175 degrees per second.
extern "C" void fn_800CA1B0(MoveOwner* o, int base, int tip, PlaceF* root, Vec3* target) {
    if (tip < 16) {
        MoveBone bones[16];
        Quat qa[16];
        Quat qb[16];
        PlaceF place;
        MoveBone pose;
        Vec3 euler;
        Vec3 dir;
        int i;

        if (root != 0) {
            BoneSetMatrix(&pose, (Mtx34*)root);
            pose.pos.x = root->pos.x;
            pose.pos.y = root->pos.y;
            pose.pos.z = root->pos.z;
        } else {
            pose.rot.x = 0.0f;
            pose.rot.y = 0.0f;
            pose.rot.z = 0.0f;
            pose.rot.w = 1.0f;
            pose.pos.x = 0.0f;
            pose.pos.y = 0.0f;
            pose.pos.z = 0.0f;
        }
        memcpy(bones, o->bones, (tip + 1) * sizeof(MoveBone));
        PSQUATMultiply(&bones[0].rot, &pose.rot, &bones[0].rot);
        {
            Quat inv;
            QuatConjugate(&inv, &pose.rot);
            QuatRotateVec(&bones[0].pos, &inv.x, &bones[0].pos);
        }
        bones[0].pos.x += pose.pos.x;
        bones[0].pos.y += pose.pos.y;
        bones[0].pos.z += pose.pos.z;
        for (i = 1; i <= tip; i++) {
            Quat inv;
            PSQUATMultiply(&bones[i].rot, &bones[i - 1].rot, &bones[i].rot);
            QuatConjugate(&inv, &bones[i - 1].rot);
            QuatRotateVec(&bones[i].pos, &inv.x, &bones[i].pos);
            bones[i].pos.x += bones[i - 1].pos.x;
            bones[i].pos.y += bones[i - 1].pos.y;
            bones[i].pos.z += bones[i - 1].pos.z;
        }
        BoneGetMatrix((Mtx34*)&place, &bones[tip]);
        place.pos.x = bones[tip].pos.x;
        place.pos.y = bones[tip].pos.y;
        place.pos.z = bones[tip].pos.z;
        MtxGetEuler(&euler, (Mtx34*)&place);
        EulerNormalize(&euler, &euler);
        if (target != 0) {
            Vec3 diff;
            diff.x = target->x - place.pos.x;
            diff.y = target->y - place.pos.y;
            diff.z = target->z - place.pos.z;
            fn_8016D440(&dir, &diff);
            o->aimYawGoal = dir.z;
        } else {
            o->aimYawGoal = euler.z;
        }
        float dist;
        float yaw;
        float turn = o->aimYawGoal - (yaw = euler.z);
        if (turn >= 180.0f) {
            turn -= 360.0f;
        } else if (turn < -180.0f) {
            turn += 360.0f;
        }
        dist = __fabsf(turn);
        if (dist < 5.0f) {
            if (target == 0) {
                o->aimYaw = yaw;
                return;
            }
        } else if (dist > 120.0f) {
            o->aimYawGoal = yaw;
        } else if (dist > 90.0f) {
            o->aimYawGoal = 90.0f * (turn < 0.0f ? -1.0f : 1.0f) + yaw;
        }
        float delta = o->aimYawGoal - o->aimYaw;
        if (delta >= 180.0f) {
            delta -= 360.0f;
        } else if (delta < -180.0f) {
            delta += 360.0f;
        }
        if (delta > 1.1920929e-7f) {
            o->aimYaw += MinF(175.0f * o->time138 / 1000.0f, delta);
        } else if (delta < -1.1920929e-7f) {
            o->aimYaw += MaxF(-(175.0f * o->time138 / 1000.0f), delta);
        }
        if (o->aimYaw >= 180.0f) {
            o->aimYaw -= 360.0f;
        } else if (o->aimYaw < -180.0f) {
            o->aimYaw += 360.0f;
        }
        float rest = o->aimYaw - euler.z;
        if (rest >= 180.0f) {
            rest -= 360.0f;
        } else if (rest < -180.0f) {
            rest = 360.0f + rest;
        }
        float share = rest / (float)(tip - base + 1);

        // conjugate rotations of the unturned chain
        for (int k = 0; k <= tip; k++) {
            QuatConjugate(&qa[k], &o->bones[k].rot);
        }
        qb[0].x = qa[0].x;
        qb[0].y = qa[0].y;
        qb[0].z = qa[0].z;
        qb[0].w = qa[0].w;
        for (i = 1; i <= tip; i++) {
            PSQUATMultiply(&qb[i - 1], &qa[i], &qb[i]);
        }
        for (i = base; i <= tip; i++) {
            Quat turnQuat;
            fn_800A039C(&turnQuat, &lbl_8039B8AC, share * (float)(i + 1));
            PSQUATMultiply(&turnQuat, &qb[i], &qb[i]);
        }
        qa[0].x = qb[0].x;
        qa[0].y = qb[0].y;
        qa[0].z = qb[0].z;
        qa[0].w = qb[0].w;
        for (i = 1; i <= tip; i++) {
            Quat inv;
            QuatConjugate(&inv, &qb[i - 1]);
            PSQUATMultiply(&inv, &qb[i], &qa[i]);
        }
        for (i = base; i <= tip; i++) {
            QuatConjugate(&o->bones[i].rot, &qa[i]);
        }
    }
}

// Walks the zone nodes against the line through the owner's (x84, y88) and the point `p`
// (y = slope * x + offset); fn_800CABE8 clears `result` on a hit.
struct LineCtx {
    float slope;      // 0x00
    float offset;     // 0x04
    MoveOwner* self;  // 0x08
    int result;       // 0x0C
};
extern "C" int fn_800CABE8(u32 unused, u32 node, float distSq, int data);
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
extern "C" int fn_800CABE8(u32 unused, u32 node, float distSq, int data) {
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
// Tells whether a vector is (nearly) zero: the zero test of the shared VecNormalize block as a helper of its
// own (same inline as in u_8002A274, u_8006C604 and u_801AE50C); fn_800CDD10 has the test without the rest.
static inline int VecIsZero(const Vec3* v) {
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);
    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0;
}

static inline void VecSub(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline float VecLenSq(const Vec3* v) {
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

// Member by member: retail keeps the three values in registers (fn_800CDD10); a struct copy loads them again.
static inline void VecCopy(Vec3* out, const Vec3* in) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

// Square-root normalize, C stand-in for the VecNormalize asm block (only usable once the unit matches).
static inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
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

// Leap handling of a moving owner: when a leap is pending (condition 0x26), tests whether the target can be
// reached from here by the start or end of the turn and flags it (0x27, with 0x28 for the end); then keeps or
// drops those flags. Returns 1 when a neo agent should look for another route.
extern "C" int fn_800CADE0(MoveOwner* o) {
    int result = 0;
    if (HasCondition(o->cond270, 0x26) && o->kind->leap[o->state288] > 0.0f) {
        float reach;
        Vec3 toTarget;
        Vec3 forward;
        Vec3 pos;
        Vec3 end;
        Vec3 mid = {0.0f, 0.0f, 0.0f};
        Vec3 target;
        Vec3 toNear;
        Vec3 toFar;
        Vec3 side;
        Vec3 up = {0.0f, 0.0f, 1.0f};
        Vec3 unitForward;
        Vec3 unitTarget;
        float near;
        float sign;
        float lengthFar;
        Vec3 farCenter;
        Vec3 nearCenter;
        u8 blocked = 1;

        fn_8016D4EC(&forward.x, o->dir);
        ConditionSetBit(o->cond270, 0x26, 0);
        reach = 57.295776f * o->kind->leap[o->state288] / o->kind->turnRate;
        near = 0.25f * reach;
        pos.x = o->x84;
        pos.y = o->y88;
        pos.z = o->z8C;
        fn_800BB8B8(o, &target);
        toTarget.x = target.x - pos.x;
        toTarget.y = target.y - pos.y;
        toTarget.z = target.z - pos.z;
        fn_800E1098(&unitForward.x, &forward.x, 1.0f);
        fn_800E1098(&unitTarget.x, &toTarget.x, 1.0f);
        float dot = unitTarget.x * unitForward.x + unitTarget.y * unitForward.y + unitTarget.z * unitForward.z;
        side.x = toTarget.y * forward.z - toTarget.z * forward.y;
        side.y = toTarget.z * forward.x - toTarget.x * forward.z;
        side.z = toTarget.x * forward.y - toTarget.y * forward.x;
        if (side.z > 0.0f) {
            sign = 1.0f;
            side.x = forward.y * up.z - forward.z * up.y;
            side.y = forward.z * up.x - forward.x * up.z;
            side.z = forward.x * up.y - forward.y * up.x;
        } else {
            sign = -1.0f;
            side.x = up.y * forward.z - up.z * forward.y;
            side.y = up.z * forward.x - up.x * forward.z;
            side.z = up.x * forward.y - up.y * forward.x;
        }
        fn_800E1098(&side.x, &side.x, reach);
        farCenter.x = pos.x + side.x;
        farCenter.y = pos.y + side.y;
        farCenter.z = pos.z + side.z;
        fn_800E1098(&side.x, &side.x, near);
        nearCenter.x = pos.x + side.x;
        nearCenter.y = pos.y + side.y;
        nearCenter.z = pos.z + side.z;
        toFar.x = target.x - farCenter.x;
        toFar.y = target.y - farCenter.y;
        toFar.z = target.z - farCenter.z;
        lengthFar = fn_800E1020(&toFar.x);
        toNear.x = target.x - nearCenter.x;
        toNear.y = target.y - nearCenter.y;
        toNear.z = target.z - nearCenter.z;
        float lengthNear = fn_800E1020(&toNear.x);
        float ratioFar = reach / lengthFar;
        float ratioNear = near / lengthNear;

        if (ratioFar < 1.0f) {
            float angle = fn_800A109C(ratioFar);
            Vec3 angles;
            fn_8016D440(&angles, &toFar);
            angles.z += sign * angle;
            EulerNormalize(&angles, &angles);
            fn_8016D4EC(&end.x, &angles.x);
            fn_800E1098(&end.x, &end.x, reach);
            end.x += farCenter.x;
            end.y += farCenter.y;
            end.z += farCenter.z;
            float forwardX = forward.x;
            float forwardY = forward.y;
            float dx = end.x - target.x;
            float dy = end.y - target.y;
            Vec3 back;
            back.x = pos.x - end.x;
            back.y = pos.y - end.y;
            back.z = pos.z - end.z;
            if (back.x * forward.x + back.y * forward.y + back.z * forward.z < 0.0f
                || dot > 0.999f) {
                float slopeForward = forwardY / forwardX;
                mid.z = 128.0f;
                float slopeEnd = dy / dx;
                float baseForward = pos.y - slopeForward * pos.x;
                float baseEnd = end.y - slopeEnd * end.x;
                mid.x = (baseEnd - baseForward) / (slopeForward - slopeEnd);
                mid.y = slopeForward * mid.x + baseForward;
                float frac;
                int cell;
                int edge;
                if ((!fn_800BB218(o, o->unk2C4, &pos, &end.x, o, &frac, &cell, &edge, o->radius900)
                        && !fn_800BB218(o, o->unk2C4, &pos, &mid.x, o, &frac, &cell, &edge, o->radius900)
                        && !fn_800BB218(o, o->unk2C4, &mid, &end.x, o, &frac, &cell, &edge, o->radius900))
                    || dot > 0.999f) {
                    ConditionSetBit(o->cond270, 0x27, 1);
                    ConditionSetBit(o->cond270, 0x28, 0);
                    blocked = 0;
                }
            }
        }

        if (blocked) {
            float angle = fn_800A109C(ratioNear);
            Vec3 angles;
            fn_8016D440(&angles, &toNear);
            angles.z += sign * angle;
            EulerNormalize(&angles, &angles);
            fn_8016D4EC(&end.x, &angles.x);
            fn_800E1098(&end.x, &end.x, near);
            end.x += nearCenter.x;
            end.y += nearCenter.y;
            end.z += nearCenter.z;
            float forwardX = forward.x;
            float forwardY = forward.y;
            float dx = end.x - target.x;
            float dy = end.y - target.y;
            Vec3 back;
            back.x = pos.x - end.x;
            back.y = pos.y - end.y;
            back.z = pos.z - end.z;
            if (back.x * (end.x - target.x) + back.y * (end.y - target.y) + back.z * (end.z - target.z)
                    > 0.0f
                || dot > 0.999f) {
                float slopeForward = forwardY / forwardX;
                mid.z = 128.0f;
                float slopeEnd = dy / dx;
                float baseForward = pos.y - slopeForward * pos.x;
                float baseEnd = end.y - slopeEnd * end.x;
                mid.x = (baseEnd - baseForward) / (slopeForward - slopeEnd);
                mid.y = slopeForward * mid.x + baseForward;
                float frac;
                int cell;
                int edge;
                if (dot > 0.999f
                    || (!fn_800BB218(o, o->unk2C4, &pos, &end.x, o, &frac, &cell, &edge, o->radius900)
                        && !fn_800BB218(o, o->unk2C4, &pos, &mid.x, o, &frac, &cell, &edge, o->radius900)
                        && !fn_800BB218(o, o->unk2C4, &mid, &end.x, o, &frac, &cell, &edge, o->radius900))) {
                    ConditionSetBit(o->cond270, 0x27, 1);
                    ConditionSetBit(o->cond270, 0x28, 1);
                }
            }
        }
    }

    if (HasCondition(o->cond270, 0x27)) {
        Vec3 heading;
        Vec3 toGoal;
        fn_8016D4EC(&heading.x, o->dir);
        fn_800BB8B8(o, &toGoal);
        toGoal.x -= o->x84;
        toGoal.y -= o->y88;
        toGoal.z -= o->z8C;
        VecNormalizeC(&heading, &heading);
        VecNormalizeC(&toGoal, &toGoal);
        if (heading.x * toGoal.x + heading.y * toGoal.y + heading.z * toGoal.z > 0.9999f) {
            ConditionSetBit(o->cond270, 0x27, 0);
            ConditionSetBit(o->cond270, 0x28, 0);
        }
    }
    if (HasCondition(o->cond270, 0x40)) {
        ConditionSetBit(o->cond270, 0x27, 0);
        ConditionSetBit(o->cond270, 0x28, 0);
    }
    if (NeoAgentIsCurrent((int)o) && !HasCondition(o->cond270, 0x27) && !HasCondition(o->cond270, 0x28)
        && !HasCondition(o->cond270, 0x40)) {
        Vec3 unitVel;
        Vec3 unitGoal;
        Vec3 toGoal;
        fn_800BB8B8(o, &toGoal);
        toGoal.x -= o->x84;
        toGoal.y -= o->y88;
        toGoal.z -= o->z8C;
        fn_800E1098(&unitVel.x, o->vel, 1.0f);
        fn_800E1098(&unitGoal.x, &toGoal.x, 1.0f);
        if (unitGoal.x * unitVel.x + unitGoal.y * unitVel.y + unitGoal.z * unitVel.z < 0.999f
            && fn_800BAF40(o) != -2 && fn_800BAF40(o) != -1) {
            result = 1;
        }
    }
    return result;
}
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
        fn_800B4C50(pos, o->id, 3, 0, 101.0f, radius);
    }
    return fn_8016F120(sound, o->pos);
}
// The kind test of fn_800CC21C. fn_800CBAA0 (earlier in the file) has the same block inlined, so it is a helper.
static inline int IsMoveKind(u32 k) {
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

// What fn_800CBAA0 draws: the owner and the root matrix it is drawn under.
struct MoveDraw {
    MoveOwner* owner;  // 0x00
    u8 pad04[0xC];
    float mtx[12];     // 0x10
};

// Draw parameters of the see-through copy (fn_800CC0F0).
static int sThermalDraw[15] = {0x4081, 0,    0,    0,    0xFF, 0xFF, 0x40, 0xFF,
                               0xFF,   0xFF, 0x40, 0xFF, (int)0xFFFF40FF, (int)0xFFFF40FF, 0};

// Draw parameters of the copy shown inside the host, tinted by the owner's brightness.
static int sHostDraw[15] = {0x1034, 0, (int)0xC1280000, 0, 0xFF, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, -1, -1, 0};

extern "C" void fn_800CC0F0(void* owner);

// Draw callback of a moving owner: hides the held node, animates the model and draws it, its pose trail and
// the copy seen from inside the host.
extern "C" int fn_800CBAA0(MoveDraw* draw, int force, int skip) {
    MoveOwner* o = draw->owner;
    if (o == 0) {
        return 1;
    }
    if (force == 0 && fn_80158AFC(OwnerId((Owner*)o), draw) != 0) {
        return 1;
    }
    u32 kind = o->kind->hash;
    if ((kind == 0x39FB0DAD || kind == 0xFE14BFB5) && skip) {
        return 1;
    }
    if (o->timer13C > 20000.0f) {
        ActorPlayAnim(o->id, 0xDBE2CAE6, o->id);
    }
    o->timer13C = 0.0f;

    int state;
    Mtx34* mtx;
    u8* map;
    int handle;
    handle = fn_800AFD48(o, &state, skip);
    map = ModelAnimate(o->model, 0, 0);
    mtx = fn_8003A1F0(handle, (Bone*)o->bones, map);
    if (WeatherGetTypeId(fn_800C5E6C(), 1) == 0x9B286E6F) {
        DeferAdd(4, (Vec3*)&o->x84, fn_800CC0F0, o);
        return 1;
    }
    if (MemFlagIsSet(o->cond270, 0x29) && (MemFlagIsSet(o->cond270, 0x29) || !(o->flags4C & 1)) && o->snaps != 0
        && o->snaps->Count() != 0) {
        DeferAdd(3, (Vec3*)&o->x84, (void (*)(void*))fn_800C9D3C, o);
    }
    if (o->state8F8 == 6) {
        float total = fn_800BA84C(9);
        float alpha = (total - o->time8FC) / total;
        alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
        if (alpha > 0.0f) {
            fn_8003F15C(handle, mtx, o->boneCount, draw->mtx, 0, alpha);
        }
        return 1;
    }
    if (!(o->flags4C & 1)) {
        if (fn_80162940(o->block894, 0x100000)) {
            if (o->node != -1) {
                ModelNodeSetup(o->model, o->node, 1, 1);
            }
            int bone = ModelFindBone(o->model, o->boneName);
            Vec3 v;
            Mtx34 m;
            v.x = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            v.y = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            v.z = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            Mtx34SetTranslation(&m, &v);
            if (bone != -1) {
                fn_8009FC6C(&mtx[bone], &mtx[bone], &m);
            }
        } else if (o->node != -1) {
            ModelNodeSetup(o->model, o->node, 0, 1);
        }
    }
    fn_8003F15C(handle, mtx, o->boneCount, draw->mtx, 0, 1.0f);
    if (HasCondition(o->cond270, 0x22)) {
        return 1;
    }
    if (!HasCondition(o->cond270, 0x21)) {
        if (state >= 6 || o->kind->hash == 0x39FB0DAD || Fn80080FA8() || HasCondition(o->cond270, 9)
            || HasCondition(o->cond270, 0xA) || skip) {
            return 1;
        }
        if (fn_80049660(GetPlayer()) && !fn_800BA7FC(0x35)) {
            return 1;
        }
    }
    if (GfxOwnerBrightness(o->id) <= 0.0f) {
        sHostDraw[4] = 0xFF;
        sHostDraw[5] = 0;
        sHostDraw[6] = 0;
    } else if (GfxOwnerBrightness(o->id) >= 1.0f) {
        sHostDraw[4] = 0xBE;
        sHostDraw[5] = 0xBE;
        sHostDraw[6] = 0xE1;
    } else {
        sHostDraw[4] = 0xFF;
        sHostDraw[5] = 0xFF;
        sHostDraw[6] = 0;
    }
    int link = o->link->host;
    if (link >= 0) {
        Actor* player = GetPlayer();
        MoveOwner* host;
        // a player inside a host only sees the hosts of class 1 and the ghosts that move
        if (!PlayerInHost(player) || HasCondition(o->cond270, 0x23)
            || ((host = ((MovePlayer*)player)->host) != 0
                && ((int)((u32)host->id >> 24) == 1
                    || ((int)((u32)host->id >> 24) == 0x13 && IsMoveKind(host->kind->hash))))) {
            if (lbl_804D4084 == 0) {
                Mtx34* linkMtx = fn_8003A1F0(link, (Bone*)o->bones, map);
                fn_8003F15C(link, linkMtx, o->boneCount, 0, sHostDraw, 1.0f);
            }
        }
    }
    return 1;
}
// Draws the owner with the sThermalDraw parameters (deferred by fn_800CBAA0 in the weather type 0x9B286E6F); an owner
// in state 6 only until its time is up.
extern "C" void fn_800CC0F0(void* owner) {
    MoveOwner* o = (MoveOwner*)owner;
    if (o != 0) {
        int state;
        Mtx34* mtx;
        int handle;
        o->timer13C = 0.0f;
        handle = fn_800AFD48(o, &state, 0);
        mtx = fn_8003A1F0(handle, (Bone*)o->bones, ModelAnimate(o->model, 0, 0));
        if (o->state8F8 == 6) {
            float total = fn_800BA84C(9);
            float alpha = (total - o->time8FC) / total;
            alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
            if (alpha > 0.0f) {
                fn_8003F15C(handle, mtx, o->boneCount, 0, sThermalDraw, 1.0f);
            }
        } else {
            fn_8003F15C(handle, mtx, o->boneCount, 0, sThermalDraw, 1.0f);
        }
    }
}
// True for the fourteen kinds (hash at the kind record's start) this check accepts.
struct MoveKindOwner {
    u8 pad00[0xC4];
    u32* kind;  // 0xC4
};
extern "C" int fn_800CC21C(MoveKindOwner* o) {
    return IsMoveKind(*o->kind);
}
extern "C" float fn_800CC308(void* self, int rise, int sweep, int* surface, int* owner);
extern "C" float fn_800CC2D0(MoveOwner* o, int sweep, int* surface, int* owner) {
    return fn_800CC308(o, 0, sweep, surface, owner);
}
// Result of the ground queries (fn_800CC8CC fills it).
struct GroundHit {
    int height;   // 0x00
    int surface;  // 0x04
    int owner;    // 0x08: the hit actor's owner id (-1: none)
};

// Stores a ground hit: the surface and owner where asked for, the height in the cache. Inlined three times.
static inline void MoveGroundStore(MoveOwner* o, GroundHit* hit, int* surface, int* owner) {
    if (surface != 0) {
        *surface = hit->surface;
    }
    if (owner != 0) {
        *owner = hit->owner;
    }
    o->floor918 = hit->height;
}

// How often each actor type refreshes its ground height (frames).
static int sFloorInterval[4] = {32, 8, 1, 1};

// Same inline as in u_8029E714.
static inline void IVec3Set(IVec3* v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Finds the ground below the owner (cached while snapRate <= 1) and keeps the owner it stands on informed.
extern "C" float fn_800CC308(void* self, int rise, int sweep, int* surface, int* owner) {
    MoveOwner* o = (MoveOwner*)self;
    if (HasCondition(o->cond270, 0x3E)) {
        return -999999.0f;
    }
    if (!ActorVisibleFlag((Actor*)o)) {
        return -999999.0f;
    }
    u32 name = o->name->model;
    if (name != 0) {
        int asset = AssetFind(-1, name);
        if (asset != -1 && asset == fn_80212730(o->id)) {
            return -999999.0f;
        }
    }
    if (o->snapRate <= 1.0f && -999999.0f != o->floor918) {
        int frame = fn_80019A04();
        if ((int)((o->id & 0xFFFFFF) + frame) % sFloorInterval[o->type26C] != 0 && fn_80212730(o->id) == -1) {
            return o->floor918;
        }
    }

    IVec3 seg[2];
    GroundHit hit;
    memset(&hit, 0, sizeof(hit));
    o->floor918 = -999999.0f;
    hit.owner = -1;

    seg[0] = *(IVec3*)o->pos;
    seg[1] = *(IVec3*)o->pos;
    seg[0].z += rise;
    seg[1].z -= 20000;
    if (o->snapRate > 1.5f) {
        seg[0].z += __abs(o->data40->height);
    }
    if (sweep != 0) {
        if (fn_8001F928(o, seg, 0x14000000, fn_800CC8CC, &hit)) {
            MoveGroundStore(o, &hit, surface, owner);
        } else {
            seg[0].z = o->pos[2] + __abs(o->data40->height);
            if (fn_8001F928(o, seg, 0x14000000, fn_800CC8CC, &hit)) {
                MoveGroundStore(o, &hit, surface, owner);
            }
        }
    } else {
        if (fn_8001F718(o, seg, 0x4000000, &o->skip50, fn_800CC8CC, &hit)) {
            MoveGroundStore(o, &hit, surface, owner);
        }
    }

    if (fn_800BA7FC(0x21)) {
        fn_80009170(&seg[0], &seg[1], 0xFF, 0xFF, 0);
        if (-999999.0f != o->floor918) {
            IVec3 a;
            IVec3 b;

            IVec3Set(&a, seg[0].x + 100, seg[0].y + 100, 100.0f + o->floor918);
            IVec3Set(&b, seg[0].x - 100, seg[0].y - 100, o->floor918 - 100.0f);
            fn_80009170(&a, &b, 0xFF, 0, 0);
            IVec3Set(&a, seg[0].x + 100, seg[0].y + 100, o->floor918 - 100.0f);
            IVec3Set(&b, seg[0].x - 100, seg[0].y - 100, 100.0f + o->floor918);
            fn_80009170(&a, &b, 0xFF, 0, 0);
            IVec3Set(&a, seg[0].x + 100, seg[0].y - 100, 100.0f + o->floor918);
            IVec3Set(&b, seg[0].x - 100, seg[0].y + 100, o->floor918 - 100.0f);
            fn_80009170(&a, &b, 0xFF, 0, 0);
            IVec3Set(&a, seg[0].x + 100, seg[0].y - 100, o->floor918 - 100.0f);
            IVec3Set(&b, seg[0].x - 100, seg[0].y + 100, 100.0f + o->floor918);
            fn_80009170(&a, &b, 0xFF, 0, 0);
        }
    }

    if (!HasCondition(o->cond270, 0x44)) {
        int below = hit.owner;
        int answer;
        if (below != -1 && QuerySend(&answer, below, 0xAFDE81D6) != 0 && answer == 1) {
            fn_80212814(o->id, hit.owner, -1, 0, 0, 0);
        } else {
            fn_8021284C(o->id);
        }
    } else {
        fn_8021284C(o->id);
    }
    return o->floor918;
}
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
// Hit filter (callback at owner +0x5FC/+0x600): whether the actor hit counts for `self`. It does not when it is `self`,
// belongs to it (its answer to the query 0x717E6E02) or has flag 2 of its state reply clear.
extern "C" int fn_800CC984(MsgActor** hit, MsgActor* self) {
    Msg400 q;
    int owner;
    if (hit[0] == 0) {
        return 1;
    }
    if (hit[0] != self) {
        if (self != 0 && QuerySend(&owner, hit[0]->id, 0x717E6E02) != 0 && owner == (int)self->id) {
            return 0;
        }
        q.actor = hit[0];
        ((MsgActor*)q.actor)->msg(0x400, &q);
        if (q.flags & 2) {
            return 1;
        }
    }
    return 0;
}
// Turns the owner toward the dodge point `side` picked: moves `dist` times the way to it (short of the owner's
// radius), updates condition 0x17 and hands the point on. Inlined for both sides.
static inline void MoveDodgeStep(MoveOwner* o, const float* point, float dist) {
    Vec3 step;

    step.x = point[0] - o->x84;
    step.y = point[1] - o->y88;
    step.z = point[2] - o->z8C;
    step.x *= dist;
    step.y *= dist;
    step.z *= dist;
    float len = fn_800E1020(&step.x) - 0.5f * o->radius900;
    if (len < 0.0f) {
        len = 0.0f;
    }
    fn_800E1098(&step.x, &step.x, len);
    step.x += o->x84;
    step.y += o->y88;
    step.z += o->z8C;
    if (fn_800BF2D0((Vec3*)&o->x84) != fn_800BF2D0(&step)) {
        ConditionUpdateBit(o->cond270, 0x17, 0);
        o->state288 = 0;
    }
    fn_800BC5A8(o, &step);
    o->state288 = 3;
    ConditionUpdateBit(o->cond270, 0x17, 1);
    OwnerValue((Owner*)o, &step);
}

// Picks (once) and follows a sideways dodge: side 1/2 looks 800-1200 units along -x/+x of the owner.
extern "C" void fn_800CCA88(void* owner, int* side) {
    int x;
    int y;
    int z;
    MoveOwner* o = (MoveOwner*)owner;
    Mtx34 mtx;

    fn_8009F63C(&mtx, o);
    x = o->pos[0];
    y = o->pos[1];
    z = o->pos[2];
    z += o->height / 2;
    float range = 800.0f + 400.0f * ((float)rand() / 32767.0f);

    IVec3 v;
    v.x = -(int)range;
    v.y = 0;
    v.z = 0;
    fn_8009F44C(&v, &mtx, &v);
    // The point on the other side.
    int otherX = -v.x;
    int otherY = -v.y;
    int otherZ = -v.z;
    v.x += x;
    v.y += y;
    v.z += z;
    otherX += x;
    otherY += y;
    otherZ += z;

    Vec3 pointA;
    Vec3 pointB;
    pointA.x = v.x;
    pointA.y = v.y;
    pointA.z = v.z;
    pointB.x = otherX;
    pointB.y = otherY;
    pointB.z = otherZ;

    float distA;
    float distB;
    int c;
    int d;
    int hitA = 0;
    int hitB = 0;
    if (fn_800BB218(o, o->unk2C4, &o->x84, &pointA.x, o, &distA, &c, &d, o->radius900)) {
        hitA = 1;
    }
    if (fn_800BB218(o, o->unk2C4, &o->x84, &pointB.x, o, &distB, &c, &d, o->radius900)) {
        hitB = 1;
    }
    if (fn_800BAF40(o) == -1 && *side == 0) {
        if (!hitA && !hitB) {
            if ((float)rand() / 32767.0f < 0.5f) {
                *side = 1;
            } else {
                *side = 2;
            }
        } else if (!hitA) {
            *side = 1;
        } else if (!hitB) {
            *side = 2;
        } else if (distB > distA && distB * range > 350.0f) {
            *side = 2;
        } else if (distA > distB && distA * range > 350.0f) {
            *side = 1;
        } else {
            *side = 0;
        }
    }
    if (*side == 1) {
        MoveDodgeStep(o, &pointA.x, distA);
    } else if (*side == 2) {
        MoveDodgeStep(o, &pointB.x, distB);
    } else {
        ConditionUpdateBit(o->cond270, 0x17, 0);
        o->state288 = 0;
    }
}
extern "C" int fn_800CD5B8(PosRecord* t, int* out);

// Squared distance from a hit to the point x, y, z.
static inline int MoveDistSq(const IVec3* a, int x, int y, int z) {
    x = a->x - x;
    y = a->y - y;
    z = a->z - z;
    return x * x + y * y + z * z;
}

// The point `length` units from x, y, z along dx, dy, dz. Retail repeats the block four times in fn_800CCFE8.
static inline void MoveStepToward(IVec3* step, int x, int y, int z, int dx, int dy, int dz, int length) {
    step->x = dx;
    step->y = dy;
    step->z = dz;
    fn_800E0E9C(step, step, length);
    step->x += x;
    step->y += y;
    step->z += z;
}

// Whether the point `length` units along dx, dy, dz lies in no navigation zone.
static inline int MoveStepBlocked(int x, int y, int z, int dx, int dy, int dz, int length) {
    Vec3 point;
    IVec3 step;

    MoveStepToward(&step, x, y, z, dx, dy, dz, length);
    point.x = step.x;
    point.y = step.y;
    point.z = step.z;
    return fn_800BF2D0(&point) == -1;
}

// Heads for the point `length` units along dx, dy, dz.
static inline void MoveStepStart(MoveOwner* o, int x, int y, int z, int dx, int dy, int dz, int length) {
    IVec3 step;
    Vec3 point;

    MoveStepToward(&step, x, y, z, dx, dy, dz, length);
    point.x = step.x;
    point.y = step.y;
    point.z = step.z;
    fn_800BC5A8(o, &point);
    ConditionUpdateBit(o->cond270, 0x17, 1);
}

// Picks a side (1/2) by casting 8000 units both ways from the owner's middle and heads `length` units that way.
extern "C" void fn_800CCFE8(void* self, int* side, int length) {
    Mtx34 mtx;
    IVec3 segA[2];
    IVec3 segB[2];
    IVec3 v;
    IVec3 hitA;
    IVec3 hitB;
    int x, y, z;
    int bx, by, bz;
    int stateA;
    int stateB;
    float distA;
    float distB;
    MoveOwner* o = (MoveOwner*)self;

    fn_8009F63C(&mtx, o);
    x = o->pos[0];
    y = o->pos[1];
    z = o->pos[2];
    z -= o->height / 2;

    v.x = -8000;
    v.y = 0;
    v.z = 0;
    fn_8009F44C(&v, &mtx, &v);
    bx = -v.x;
    by = -v.y;
    bz = -v.z;
    v.x += x;
    v.y += y;
    v.z += z;
    bx += x;
    by += y;
    bz += z;

    segA[0].x = x;
    segA[0].y = y;
    segA[0].z = z;
    segA[1] = v;
    segB[0].x = x;
    segB[0].y = y;
    segB[0].z = z;
    segB[1].x = bx;
    segB[1].y = by;
    segB[1].z = bz;

    stateA = 0;
    stateB = 0;

    if (fn_8001F928(o, segA, 0x20000000, (int (*)(int*, int*))fn_800CD5B8, (GroundHit*)&hitA)) {
        stateA = 1;
        distA = MoveDistSq(&hitA, x, y, z);
    } else {
        distA = 3.4028235e38f;
    }
    if (MoveStepBlocked(x, y, z, v.x - x, v.y - y, v.z - z, length)) {
        stateA = -1;
    }
    if (fn_8001F928(o, segB, 0x20000000, (int (*)(int*, int*))fn_800CD5B8, (GroundHit*)&hitB)) {
        stateB = 1;
        distB = MoveDistSq(&hitB, x, y, z);
    } else {
        distB = 3.4028235e38f;
    }
    bx -= x;
    by -= y;
    bz -= z;
    if (MoveStepBlocked(x, y, z, bx, by, bz, length)) {
        stateB = -1;
    }

    if (*side == 0) {
        if (stateA != -1 && stateB != -1) {
            if ((float)rand() / 32767.0f > 0.5f) {
                *side = 2;
            } else {
                *side = 1;
            }
        } else if (stateA != -1) {
            *side = 1;
        } else if (stateB != -1) {
            *side = 2;
        }
    }
    if (*side == 1 && stateA != -1) {
        MoveStepStart(o, x, y, z, v.x - x, v.y - y, v.z - z, length);
        distB = distA;
    } else if (*side == 2 && stateB != -1) {
        MoveStepStart(o, x, y, z, bx, by, bz, length);
    } else {
        distB = 0.0f;
        *side = 0;
        ConditionUpdateBit(o->cond270, 0x17, 0);
    }
    if (distB < 600000.0f) {
        *side = 0;
    }
}
// Copies the actor's integer position (+0x30) out.
extern "C" int fn_800CD5B8(PosRecord* t, int* out) {
    out[0] = t->x;
    out[1] = t->y;
    out[2] = t->z;
    return 1;
}
// Random tuning values of one of the move styles (0-3).
struct MoveStyle {
    int unk00;
    float unk04;  // 0x04
    float unk08;
    float unk0C;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    int style;    // 0x20
};

extern "C" void fn_800CD5D8(MoveStyle* s, int style) {
    s->style = style;
    if (style < 0 || style >= 5) {
        s->style = 1;
    }
    switch (s->style) {
    case 0:
        s->unk04 = (Rand() % 65 + 1) / 100.0f;
        s->unk0C = (Rand() % 45 + 1) / 100.0f;
        s->unk08 = (Rand() % 65 + 1) / 100.0f;
        s->unk10 = (Rand() % 50 + 1) / 100.0f;
        s->unk14 = 7.0f;
        s->unk18 = 0.25f;
        s->unk1C = 0.0f;
        break;
    case 1:
    default:
        s->unk04 = (Rand() % 90 + 1) / 100.0f;
        s->unk0C = (Rand() % 90 + 1) / 100.0f;
        s->unk08 = (Rand() % 90 + 1) / 100.0f;
        s->unk10 = (Rand() % 80 + 1) / 100.0f;
        s->unk14 = 5.0f;
        s->unk18 = 0.5f;
        s->unk1C = 0.05f;
        break;
    case 2:
        s->unk04 = (Rand() % 60 + 41) / 100.0f;
        s->unk0C = (Rand() % 70 + 31) / 100.0f;
        s->unk08 = (Rand() % 70 + 31) / 100.0f;
        s->unk10 = (Rand() % 70 + 31) / 100.0f;
        s->unk14 = 2.0f;
        s->unk18 = 1.0f;
        s->unk1C = 0.5f;
        break;
    case 3:
        s->unk04 = (Rand() % 30 + 71) / 100.0f;
        s->unk0C = (Rand() % 30 + 71) / 100.0f;
        s->unk08 = (Rand() % 30 + 71) / 100.0f;
        s->unk10 = (Rand() % 30 + 71) / 100.0f;
        s->unk14 = 0.5f;
        s->unk18 = 1.5f;
        s->unk1C = 0.9f;
        break;
    }
}
// Steering callback (owner +0x5A0 list): `out` is the way from the followed target to the owner, with the length the
// owner's kind asks for (100 without a kind). Returns its weight, 0.7, or 0 when there is nothing to steer by.
extern "C" float fn_800CDBE0(MoveOwner* o, Vec3* out) {
    float length = 100.0f;
    MoveOwner* target;
    if (o == 0 || out == 0) {
        return 0.0f;
    }
    if (o == 0) { // retail tests it again
        return 0.0f;
    }
    target = (MoveOwner*)FollowGetTargetObj(o->cond270);
    if (target == 0) {
        return 0.0f;
    }
    IVec3 d;
    d.x = o->pos[0] - target->pos[0];
    d.y = o->pos[1] - target->pos[1];
    d.z = o->pos[2] - target->pos[2];
    if ((d.x | d.y | d.z) == 0) {
        return 0.0f;
    }
    if (o->kind != 0) {
        length = o->kind->followDist;
    }
    out->x = d.x;
    out->y = d.y;
    out->z = d.z;
    fn_800E1098(&out->x, &out->x, length);
    return 0.7f;
}
// Moves the owner by one step of its velocity: collides against zones, slides along walls and stops short of
// actors in the way. Returns the fraction of the step that was covered.
extern "C" float fn_800CDD10(void* owner) {
    MoveOwner* o = (MoveOwner*)owner;
    float result = 1.0f;

    if (o->state2C0 != 1 && o->unk2C4 == -1) {
        o->vel[0] = 0.0f;
        o->vel[1] = 0.0f;
        o->vel[2] = 0.0f;
        o->type26C = 0;
        return 0.0f;
    }

    Vec3 probe;
    Vec3 end;
    Vec3 target;
    Vec3 step;
    Vec3 start;
    float t = o->time138 / 1000.0f;
    step.x = o->vel[0] * t;
    step.y = o->vel[1] * t;
    step.z = o->vel[2] * t;
    start = *(Vec3*)&o->x84;
    target = *(Vec3*)&o->x84;
    target.x += step.x;
    target.y += step.y;
    target.z += step.z;
    probe = target;
    end = target;

    if (HasCondition(o->cond270, 1) || (HasCondition(o->cond270, 0) && o->unk2C4 == -1)) {
        *(Vec3*)&o->x84 = target;
        o->pos[0] = o->x84;
        o->pos[1] = o->y88;
        o->pos[2] = o->z8C;
        return 1.0f;
    }

    Vec3 limit;
    Vec3 diff;
    fn_800BB8B8(o, &limit);
    VecSub(&diff, &limit, (Vec3*)&o->x84);
    if (!VecIsZero(&limit) && VecLenSq(&step) > VecLenSq(&diff)) {
        VecCopy(&end, &limit);
        VecCopy(&target, &limit);
    }

    float frac;
    int cell;
    int side;
    if (fn_80049940() == 0 && fn_800BA7FC(0x2B) == 0) {
        float hitT;
        MoveOwner* other;
        float radius;

        if (ZoneFindNearestHit(o, (Vec3*)&o->x84, &end, &hitT, (int*)&other, &radius, -1)) {
            int type = (int)((u32)other->id >> 24);
            if (type != 2 && type != 1 && hitT < 1.0f) {
                Msg400 q;
                SendMsg(other->id, 0x400, &q);
                if (q.flags & 2) {
                    Vec3 centre;
                    Vec3 away;

                    centre.x = other->pos[0];
                    centre.y = other->pos[1];
                    centre.z = other->pos[2];
                    away.x = end.x - centre.x;
                    away.y = end.y - centre.y;
                    away.z = end.z - centre.z;
                    fn_800E1098(&away.x, &away.x, radius + o->radius900);
                    end.x = away.x + centre.x;
                    end.y = away.y + centre.y;
                    end.z = away.z + centre.z;
                    result = hitT;
                    target = end;
                }
            }
        }
    }

    if (o->state2C0 != 1) {
        ConditionUpdateBit(o->cond270, 7, 0);
        if (fn_800BB218(o, o->unk2C4, &start, &target.x, o, &frac, &cell, &side, o->radius900)) {
            float length = fn_800E1020(&step.x);
            float frac2;
            int cell2;
            int side2;

            length *= 1.0f - frac;
            frac = 0.0f;
            ConditionUpdateBit(o->cond270, 7, 1);
            fn_800BAFF8(frac, length, o, &step, cell, side, &target);
            step.x *= frac;
            step.y *= frac;
            step.z *= frac;
            start.x += step.x;
            start.y += step.y;
            start.z += step.z;
            probe = start;
            if (fn_800BB218(o, o->unk2C4, &probe, &target.x, o, &frac2, &cell2, &side2, o->radius900)) {
                frac = 0.0f;
                if (cell != cell2 || (cell == cell2 && side != side2)) {
                    end = start;
                } else {
                    Vec3 slide;
                    fn_800BAF78(&slide, o->unk2C4, cell2, side2);
                    fn_800E1098(&slide.x, &slide.x, 5.0f);
                    end = *(Vec3*)&o->x84;
                    end.x += slide.x;
                    end.y += slide.y;
                    end.z += slide.z;
                }
            } else {
                end = target;
            }
            result = MinF(result, frac);
        } else {
            end = target;
        }
    }

    *(Vec3*)&o->x84 = end;
    o->pos[0] = o->x84;
    o->pos[1] = o->y88;
    o->pos[2] = o->z8C;
    return result;
}
// The owner query of message 0x400 as the slot update reads it.
struct SlotQuery {
    void* actor;  // 0x00
    u32 unk04;
    u32 unk08;
    int state;    // 0x0C
    u8 pad10[0x10];
};

// u_800B1834's OwnerUpdateSlot1 without its actor-class test; `clearEvent` also drops flag 1 afterwards
// (only fn_800CE538 and fn_800CEB84 do). Inlined into the four per-frame functions below, each repeating its own
// null check, and into fn_800CEB84 / fn_800CECCC.
static inline void MoveUpdateSlot1(MoveOwner* o, int clearEvent) {
    if (o == 0) {
        return;
    }

    MoveSlot* slot = &o->slot1;
    SlotQuery msg;
    if (slot->flags & 1) {
        if (slot->actorId == -1 || o->callback == 0 || o->callback(o, slot->actorId) != 0) {
            SendMsg(slot->actorId, 0x400, &msg);
            if (msg.state == 0) {
                BitClear(&slot->flags, 2);
                BitClear(&slot->flags, 0);
                BitClear(&slot->flags, 1);
            } else if (slot->flags & 4) {
                slot->timer -= o->time138;
                if (slot->timer <= 0.0f) {
                    BitClear(&slot->flags, 0);
                    BitClear(&slot->flags, 2);
                }
            } else if (!(slot->flags & 2) && !(slot->flags & 0x10)) {
                slot->flags |= 4;
            }
        } else {
            BitClear(&slot->flags, 2);
            BitClear(&slot->flags, 0);
            BitClear(&slot->flags, 1);
        }
    }
    if (clearEvent) {
        BitClear(&slot->flags, 1);
    }
}

// Makes the owner's noise heard: registers it as a sight and sound target unless condition 9, 0xA or 0xB is set.
static inline void MoveReportTarget(MoveOwner* o, u32 flags) {
    if (o->kind908 != 0 && !HasCondition(o->cond270, 0xB) && !HasCondition(o->cond270, 9)
        && !HasCondition(o->cond270, 0xA)) {
        fn_800B42E0(&o->x84, o->id, 3, flags, 101.0f);
        fn_800B4C50(&o->x84, o->id, 3, flags, 101.0f, 1001.0f);
    }
}

// Per-frame sense update of a moving owner (variant A).
extern "C" int fn_800CE328(MoveOwner* o) {
    if (o == 0) {
        return 0;
    }
    if (!MemFlagIsSet(o->cond270, 5)) {
        fn_800B2E34(o, 0, 0);
        fn_800B3164(o, 0, 0);
        MoveUpdateSlot1(o, 0);
    } else {
        OwnerUpdateSlots((Owner*)o);
    }
    MoveReportTarget(o, 0x13);
    return 1;
}
// Per-frame sense update (variant B).
extern "C" int fn_800CE538(MoveOwner* o) {
    if (o == 0) {
        return 0;
    }
    if (!MemFlagIsSet(o->cond270, 5)) {
        fn_800B2E34(o, 0, 1);
        fn_800B3164(o, 0, 1);
        MoveUpdateSlot1(o, 1);
        OwnerExpireAnimActors(o);
    } else {
        OwnerUpdateSlots((Owner*)o);
    }
    MoveReportTarget(o, 0x12);
    return 1;
}
// Per-frame sense update (variant C).
extern "C" int fn_800CE75C(MoveOwner* o) {
    if (o == 0) {
        return 0;
    }
    if (!MemFlagIsSet(o->cond270, 5)) {
        fn_800B2E34(o, 1, 0);
        fn_800B3164(o, 1, 0);
        MoveUpdateSlot1(o, 0);
    } else {
        OwnerUpdateSlots((Owner*)o);
    }
    MoveReportTarget(o, 0x11);
    return 1;
}
// Per-frame sense update (variant D).
extern "C" int fn_800CE96C(MoveOwner* o) {
    if (o == 0) {
        return 0;
    }
    if (!MemFlagIsSet(o->cond270, 5)) {
        fn_800B2E34(o, 0, 1);
        fn_800B3164(o, 0, 1);
        MoveUpdateSlot1(o, 0);
        OwnerExpireAnimActors(o);
    } else {
        OwnerUpdateSlots((Owner*)o);
    }
    MoveReportTarget(o, 0x12);
    return 1;
}
// Behaviour slot 1 update on its own, with and without dropping the event flag.
extern "C" void fn_800CEB84(MoveOwner* o) {
    MoveUpdateSlot1(o, 1);
}
extern "C" void fn_800CECCC(MoveOwner* o) {
    MoveUpdateSlot1(o, 0);
}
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
// Whether the owner's list holds a hash (inlined four times below).
static inline int MoveOwnerKnows(MoveOwner* o, u32 hash) {
    for (u32* p = o->known->Begin(); p != o->known->End(); p++) {
        if (*p == hash) {
            return 1;
        }
    }
    return 0;
}

// As fn_800CEE08, for actor `id` seen by `self`: ghosts must not be on the owner's list, class 2 is refused
// while the list holds 0x30029DB3, and class 1 is always refused.
extern "C" int fn_800CEEC8(MoveOwner* self, u32 id) {
    Msg400 q;
    memset(&q, 0, sizeof(q));
    MoveOwner* other;
    if (SendMsg(id, 0x400, &q) == 0 || (other = (MoveOwner*)q.actor) == 0) {
        return 0;
    }
    int type = (int)(id >> 24);
    if ((type == 0x13 || type == 2) && (!(q.flags & 2) || q.f10 < 1.1920929e-7f || q.state == 0)) {
        return 0;
    }
    if (type == 0x13) {
        if (HasCondition(other->cond270, 0xB) != 0) {
            return 0;
        }
        if (MoveOwnerKnows(self, other->kind908)) {
            return 0;
        }
    } else if (type == 2) {
        if (MoveOwnerKnows(self, 0x30029DB3)) {
            return 0;
        }
    } else if (type == 1) {
        return 0;
    }
    return 1;
}
// fn_800CEEC8 without the class 1 refusal.
extern "C" int fn_800CF064(MoveOwner* self, u32 id) {
    Msg400 q;
    memset(&q, 0, sizeof(q));
    MoveOwner* other;
    if (SendMsg(id, 0x400, &q) == 0 || (other = (MoveOwner*)q.actor) == 0) {
        return 0;
    }
    int type = (int)(id >> 24);
    if ((type == 0x13 || type == 2) && (!(q.flags & 2) || q.f10 < 1.1920929e-7f || q.state == 0)) {
        return 0;
    }
    if (type == 0x13) {
        if (HasCondition(other->cond270, 0xB) != 0) {
            return 0;
        }
        if (MoveOwnerKnows(self, other->kind908)) {
            return 0;
        }
    } else if (type == 2) {
        if (MoveOwnerKnows(self, 0x30029DB3)) {
            return 0;
        }
    }
    return 1;
}
// 0x800CF1F0-0x800CF2E0: the pose array's template copies (Commit, Append, GetAlignment, element loops).
