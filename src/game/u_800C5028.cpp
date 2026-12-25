// u_800C5028.cpp (0x800C5028-0x800C6E8C): actor animation-state table lookup, the actor play-anim / anim-ref
// helpers, pending actor messages, and the camera slot system (128 slots at .bss 0x8044FE00, the per-view
// slot heads .data 0x8039B760, the camera tunables .sbss 0x804D48A8-0x804D48D0).
// The old range 0x800C5028-0x800D0254 held four files; cuts at 0x800C6E8C, 0x800C99E8 and 0x800CF2E0.
// Boundary evidence (end 0x800C6E8C): the next file's .sdata2 pool starts at 0x804D6F10 with its own
// int-to-float double (this file's is 0x804D6EE8, pool 0x804D6EE0-0x804D6F10), and it calls ActorPlayAnim
// (0x3C bytes, defined here) out of line, which CodeWarrior would auto-inline inside one file. The empty
// fn_800C6E88 (called from u_800F73C8) could sit on either side; kept here.
// Not split further: the anim/message helpers (0x800C5028-0x800C5920, .sbss 0x804D4890-0x804D48A8, .bss
// 0x8044F600) read no floats and nothing here calls them out of line, so there is no evidence for a cut
// before the camera code.
// Names are descriptive guesses; the code is matched against the retail DOL unless noted.

typedef unsigned long u32;
typedef signed long s32;
typedef unsigned char u8;

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void qsort(void* base, unsigned long n, unsigned long size, int (*cmp)(const void*, const void*));
void fn_80026660(int msg, void* handler, int arg);
int fn_80084540(int to, int msg, void* data, void* result);
}
void AnimAbortB(int anim);
void AnimAbortA(int anim);
void AnimUnref(int anim);
void AnimRef(int anim);

// A sorted table entry: an animation key and the list of states that use it.
struct AnimTableEntry {
    u32 key;      // 0x00
    u32* states;  // 0x04
    int count;    // 0x08
};

// A message queued for later delivery (a pooled singly linked list).
struct PendingMsg {
    int arg0;          // 0x00
    int target;        // 0x04
    int arg1;          // 0x08
    PendingMsg* next;  // 0x0c
};

extern AnimTableEntry* lbl_804D4898;  // sorted animation table
extern int lbl_804D489C;              // entries in the table
extern int lbl_804D48A0;
extern PendingMsg* lbl_804D4890;      // queued messages
extern PendingMsg* lbl_804D4894;      // free pool
extern PendingMsg lbl_8044F600[128];  // message pool

// The camera slots: lbl_8039B760 maps a view number to a slot (-1 when unused).
struct Vec3 {
    float x, y, z;
};
struct Mtx33 {
    float m[3][3];
};
struct Point3 {
    float v[3];
};
struct CameraView {
    Mtx33 rot;        // 0x00
    Point3 pos;       // 0x24
};
struct CameraObj {
    CameraView view;  // 0x00
    char pad30[4];
    float fov;        // 0x34
    char pad38[8];
    float unk40;      // 0x40
    float unk44;      // 0x44
    float unk48;      // 0x48
    int color[3];     // 0x4c
};
struct CameraSlot {
    CameraObj* camera;                             // 0x00
    void (*update)(float dt, CameraObj*, int top);  // 0x04
    void (*callback)(CameraObj*, int, int, int, int);                  // 0x08
    int view;                                      // 0x0c
    int next[4];                                   // 0x10  next slot per view
    float lastTime;                                // 0x20
};
extern int lbl_8039B760[4];
extern int lbl_804D2BA0;  // first free slot
extern "C" float fn_802A1DA4();
void LinkInfoInit(void* p);
extern CameraSlot lbl_8044FE00[];
extern int lbl_804D48C4;  // current view
extern int lbl_804D48C8;  // view count
extern int gCamLetterbox;
extern float gAspectScale;
extern int lbl_804D4084;
extern float lbl_804D48A8;
extern float lbl_804D48AC;
extern float lbl_804D48B0;
extern float lbl_804D48B4;
extern int lbl_804D48B8;
extern int lbl_804D48BC;
extern int lbl_804D48C0;
CameraObj* CameraTable();
int HuntBotHit(void* obj, float* p);
void ViewFrustumUpdate(float* out, const Vec3* eye, const Vec3* side, const Vec3* fwd, float nearDist, float aspect,
                       float scale, float farDist);
extern "C" {
float fn_800097B4(void);
float fn_80009398(float value, int which);
void fn_800A025C(Vec3* out, void* m, int col);
void fn_800A0100(void* m);
void fn_800A0094(Vec3* out, Vec3* in);
void fn_800087D8(int r, int g, int b);
void fn_80008940(int r, int g, int b);
void fn_800094D8(int a, int b);
void fn_800098B8(CameraObj* cam);
}
extern "C" void fn_800C5E00(int view, int a, int b, int c, int d);

int AnimEntryCompare(const u32* a, const u32* b);
int ActorPendingMsgHandler(int self, int msg, int* data);

// 0x800C5028: does an animation key allow a state? Binary search of the table by key, then a scan of the key's
// state list: 1 if `state` is listed, 0 if not, -1 if the key is missing. The function is 0xC8 bytes: the 4-byte
// `b` at 0x800C50EC (a dead loop branch after the last return) is part of it, not a separate function.
// 1 diff left: ours also emits a dead epilogue `blr` after that `b`; no other retail function ends in blr + b.
int ActorAnimState(int key, u32 state)
{
    AnimTableEntry* table = lbl_804D4898;
    int lo = 0;
    int hi = lbl_804D489C;
    int found = -1;

    if (table == 0) {
        return -1;
    }
    while (lo <= hi && found == -1) {
        int mid = (lo + hi) / 2;
        u32 k = table[mid].key;

        if (k == key) {
            found = mid;
        } else if (key < k) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    if (found >= 0) {
        u32 i;

        table = table + found;
        for (i = 0; i < table->count; i++) {
            if (state == table->states[i]) {
                return 1;
            }
        }
        return 0;
    }
    return -1;
}

// 0x800C50F0: empty
void ActorAnimNop()
{
}

// 0x800C50F4: installs the animation table, sorts it and drops the unused (-1) entries
void ActorAnimTableSet(int count, AnimTableEntry* table, u32* lists)
{
    int i;
    int dropped = 0;
    int offset = 0;

    lbl_804D4898 = table;
    lbl_804D489C = count;
    for (i = 0; i < count; i++) {
        AnimTableEntry* e = (AnimTableEntry*)((char*)lbl_804D4898 + offset);

        if (e->key == (u32)-1) {
            dropped++;
        }
        offset += 12;
        e->states = lists + (int)e->states;
    }
    qsort(lbl_804D4898, count, 12, (int (*)(const void*, const void*))AnimEntryCompare);
    lbl_804D489C = count - dropped;
}

// 0x800C5190: qsort comparator for the animation table
int AnimEntryCompare(const u32* a, const u32* b)
{
    return (*a < *b) ? -1 : 1;
}

// 0x800C51AC: empty
extern "C" void fn_800C51AC()
{
}

// 0x800C51B0: takes or drops an animation reference
void ActorAnimRef(int anim, int release)
{
    if (release != 0) {
        AnimAbortA(anim);
    } else {
        AnimAbortB(anim);
    }
}

// 0x800C51E0: takes or drops an animation reference (other pair)
void ActorAnimRef2(int anim, int release)
{
    if (release != 0) {
        AnimRef(anim);
    } else {
        AnimUnref(anim);
    }
}

// Sends message 0x7000 to an actor's script: an event hash and one argument.
// Evidence for the helper: fn_800C5210 has 17 expansions of this block, each with its own message and
// result slots on the stack.
static inline int ActorScriptSend(int actor, int event, int arg)
{
    int msg[4];
    int result;

    msg[0] = 0;
    msg[1] = event;
    msg[2] = arg;
    return fn_80084540(actor, 0x7000, msg, &result);
}

// 0x800C5210: turns the actor messages that scripts listen for into script events.
extern "C" int fn_800C5210(int actor, int msg, int* data)
{
    switch (msg) {
    case 0x800:
        return ActorScriptSend(actor, 0x2170BB9E, actor);
    case 0x803:
        return ActorScriptSend(actor, 0xBC805C38, actor);
    case 0x801:
        return ActorScriptSend(actor, 0xC2361368, actor);
    case 0x802:
        return ActorScriptSend(actor, 0xDC04E3D5, actor);
    case 0xC00:
        if (data[1] != 0) {
            ActorScriptSend(actor, 0xA6CB0022, actor);
        } else {
            ActorScriptSend(actor, 0xF6239C09, actor);
        }
        return 0;
    case 0x405:
        return ActorScriptSend(actor, 0xD3F42F24, data[2]);
    case 0x406:
        return ActorScriptSend(actor, 0x3FB04868, data[2]);
    case 0x3405:
        return ActorScriptSend(actor, data[1], -1);
    case 0xC06:
        if (data[1] == 0x1B83833F) {
            return ActorScriptSend(actor, data[2], data[3]);
        }
        return ActorScriptSend(actor, data[1], data[3]);
    case 0x3005:
        return ActorScriptSend(actor, data[1], -1);
    case 0x240E:
    case 0x6202:
        return ActorScriptSend(actor, data[1], -1);
    case 0x240F:
        return ActorScriptSend(actor, data[1], -1);
    case 0x407: {
        int result = ActorScriptSend(actor, data[5], data[2]);
        if (result == 0) {
            result = ActorScriptSend(actor, 0xA464660E, data[2]);
        }
        if (result == -1) {
            return 1;
        }
        return 0;
    }
    case 0x7404: {
        int event;
        if (data[2] == 1) {
            event = 0x131A2E40;
        } else if (data[2] == 2) {
            event = 0xE3CC06F4;
        } else {
            event = 0xCD738EEE;
        }
        return ActorScriptSend(actor, event, data[1]);
    }
    default:
        return 0;
    }
}

// 0x800C5654: tells an actor to play an animation
void ActorPlayAnim(int actor, u32 key, int arg)
{
    int msg[3];
    char result[4];

    msg[0] = 0;
    msg[1] = key;
    msg[2] = arg;
    fn_80084540(actor, 0x7000, msg, result);
}

// 0x800C5690: clears the animation table
void ActorAnimTableClear()
{
    lbl_804D4898 = 0;
}

// 0x800C569C: delivers the queued play-animation messages and recycles them
void ActorPendingMsgsFlush()
{
    PendingMsg* m = lbl_804D4890;
    PendingMsg* done;

    lbl_804D4890 = 0;
    while (m != 0) {
        ActorPlayAnim(m->target, m->arg0, m->arg1);
        if (m != 0) {
            done = m;
            m = m->next;
            done->next = lbl_804D4894;
            lbl_804D4894 = done;
        }
    }
}

// 0x800C5724: clears a counter
void ActorCounterClear()
{
    lbl_804D48A0 = 0;
}

// 0x800C5730: builds the free pool of queued messages and registers the handler
void ActorPendingMsgsInit()
{
    int i;
    PendingMsg* head;

    memset(lbl_8044F600, 0, 0x800);
    head = 0;
    lbl_804D4890 = 0;
    lbl_804D4894 = head;
    for (i = 0; i < 128; i++) {
        lbl_8044F600[i].next = head;
        head = &lbl_8044F600[i];
    }
    lbl_804D4894 = head;
    fn_80026660(0x4D, (void*)ActorPendingMsgHandler, 0);
}

// 0x800C5898: message handler that queues play-animation requests (message 0x7001)
int ActorPendingMsgHandler(int self, int msg, int* data)
{
    if (msg == 0x7001) {
        int target = data[1];
        int arg0 = data[2];
        int arg1 = data[3];
        PendingMsg* m;

        if (lbl_804D4894 != 0) {
            PendingMsg** link = &lbl_804D4890;
            PendingMsg* p;

            for (p = lbl_804D4890; p != 0; p = p->next) {
                link = &p->next;
            }
            *link = lbl_804D4894;
            lbl_804D4894 = lbl_804D4894->next;
            (*link)->next = 0;
            m = *link;
        } else {
            m = 0;
        }
        if (m != 0) {
            m->target = target;
            m->arg0 = arg0;
            m->arg1 = arg1;
        }
        return 1;
    }
    return 0;
}

// The active camera (the shared one when gCamLetterbox is set).
// Evidence for the helper: fn_800C5920, fn_800C5A44, fn_800C5B6C and fn_800C6448 hold the same block.
static inline CameraObj* ActiveCameraGet()
{
    if (gCamLetterbox != 0) {
        return CameraTable();
    }
    if (lbl_8039B760[lbl_804D48C4] != -1) {
        return lbl_8044FE00[lbl_8039B760[lbl_804D48C4]].camera;
    }
    return 0;
}

static inline float FloatMin(float a, float b)
{
    return (a < b) ? a : b;
}

// 0x800C5920: the smallest squared distance from a point to any view's camera
extern "C" float fn_800C5920(Vec3* p)
{
    float best = 3.4028235e38f;
    int view = lbl_804D48C4;
    int count = (int)FloatMin((float)lbl_804D48C8, 4.0f);
    int i;

    for (i = 0; i != count; i++) {
        CameraObj* cam;
        float dx, dy, dz, d;

        lbl_804D48C4 = i;
        cam = ActiveCameraGet();
        dx = cam->view.pos.v[0] - p->x;
        dy = cam->view.pos.v[1] - p->y;
        dz = cam->view.pos.v[2] - p->z;
        d = dx * dx + dy * dy + dz * dz;
        best = (best < d) ? best : d;
    }
    lbl_804D48C4 = view;
    return best;
}

// 0x800C5A44: the smallest dot product of a direction with any view's camera axis 1
extern "C" float fn_800C5A44(Vec3* dir)
{
    float best = 1.0f;
    int view = lbl_804D48C4;
    int count = (int)FloatMin((float)lbl_804D48C8, 4.0f);
    int i;

    for (i = 0; i != count; i++) {
        Vec3 axis;

        lbl_804D48C4 = i;
        fn_800A025C(&axis, ActiveCameraGet(), 1);
        float d = dir->x * axis.x + dir->y * axis.y + dir->z * axis.z;
        best = (best < d) ? best : d;
    }
    lbl_804D48C4 = view;
    return best;
}

// Inline vector setter: retail evaluates the six corner values of fn_800C5B6C's box as call arguments
// (z, y, x order, interleaved), not as six separate assignments.
static inline void Vec3Put(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// The frustum of the active camera.
static inline void CameraFrustum(float* out, float aspect, float nearDist, float farDist)
{
    Vec3 up;
    Vec3 side;
    Vec3Put(&up, 0.0f, 1.0f, 0.0f);
    Vec3Put(&side, 0.0f, 0.0f, 1.0f);
    CameraObj* cam = ActiveCameraGet();
    CameraView m;
    m.rot = cam->view.rot;
    m.pos = cam->view.pos;
    fn_800A0100(&m);
    fn_800A0094(&up, &up);
    fn_800A0094(&side, &side);
    ViewFrustumUpdate(out, (Vec3*)m.pos.v, &side, &up, nearDist, aspect, 1.0f, farDist);
}

// 0x800C5B6C: true when the cube of half size r around pos is in any view's frustum
extern "C" int fn_800C5B6C(Vec3* pos, float r)
{
    int view = lbl_804D48C4;
    int hit = 0;
    int count;
    int i;
    Vec3 box[2];

    Vec3Put(&box[0], pos->x - r, pos->y - r, pos->z - r);
    Vec3Put(&box[1], pos->x + r, pos->y + r, pos->z + r);
    count = (int)FloatMin((float)lbl_804D48C8, 4.0f);
    for (i = 0; i != count; i++) {
        float frustum[28];

        lbl_804D48C4 = i;
        fn_800097B4();
        CameraFrustum(frustum, gAspectScale, fn_80009398(-2.0f, 2), fn_80009398(-2.0f, 9));
        if (HuntBotHit(frustum, &box[0].x) != -1) {
            hit = 1;
        }
    }
    lbl_804D48C4 = view;
    return hit;
}

// 0x800C5DD8: the current view's camera
extern "C" CameraObj* fn_800C5DD8()
{
    return lbl_8044FE00[lbl_8039B760[lbl_804D48C4]].camera;
}

// 0x800C5E00: runs a view's callback
// The four extra arguments are passed through to the callback (callers pass 1, two anim values, 0).
extern "C" void fn_800C5E00(int view, int a, int b, int c, int d)
{
    if (lbl_8039B760[view] != -1) {
        int i = lbl_8039B760[view];

        if (lbl_8044FE00[i].callback != 0) {
            lbl_8044FE00[i].callback(lbl_8044FE00[i].camera, a, b, c, d);
        }
    }
}

// 0x800C5E5C: counts one more view
extern "C" void fn_800C5E5C()
{
    lbl_804D48C8 += 1;
}

// 0x800C5E6C: the current view number
extern "C" int fn_800C5E6C()
{
    return lbl_804D48C4;
}

// 0x800C5E74: selects a view; true when it has a camera
extern "C" int fn_800C5E74(int view)
{
    lbl_804D48C4 = view;
    return lbl_8039B760[view] != -1;
}

// Sends the rest of a slot's camera settings to the renderer.
// Evidence for the helper: the same block ends fn_800C5E9C, fn_800C5FB4 and fn_800C60C4.
static inline void CameraSlotApply(int slot, int keep)
{
    if (keep == 0) {
        fn_80009398(lbl_8044FE00[slot].camera->unk44, 8);
        fn_80009398(lbl_8044FE00[slot].camera->unk48, 9);
        fn_800087D8(lbl_8044FE00[slot].camera->color[0], lbl_8044FE00[slot].camera->color[1],
                    lbl_8044FE00[slot].camera->color[2]);
        fn_80008940(lbl_8044FE00[slot].camera->color[0], lbl_8044FE00[slot].camera->color[1],
                    lbl_8044FE00[slot].camera->color[2]);
        fn_800094D8(5, 1);
    }
    fn_800098B8(lbl_8044FE00[slot].camera);
}

// Sets the two range settings of a camera; offset is added to the second one.
static inline void CameraSlotRange(int slot, float zoom, float offset)
{
    fn_80009398(lbl_8044FE00[slot].camera->fov, 2);
    fn_80009398(zoom + offset, 3);
}

// 0x800C5E9C: makes the current view's camera the active one
extern "C" int fn_800C5E9C(int keep)
{
    int slot = lbl_8039B760[lbl_804D48C4];

    if (slot != -1) {
        float zoom = lbl_8044FE00[slot].camera->unk40;

        if (lbl_804D4084 != 0) {
            zoom *= 2.0f;
        }
        CameraSlotRange(slot, zoom, 0.0f);
        CameraSlotApply(slot, keep);
        return 1;
    }
    return 0;
}

// 0x800C5FB4: the same with a given field of view
extern "C" int fn_800C5FB4(float fov, int keep)
{
    int slot = lbl_8039B760[lbl_804D48C4];

    if (slot != -1) {
        float zoom = lbl_8044FE00[slot].camera->unk40;

        if (lbl_804D4084 != 0) {
            zoom *= 2.0f;
        }
        fn_80009398(fov, 2);
        fn_80009398(zoom, 3);
        CameraSlotApply(slot, keep);
        return 1;
    }
    return 0;
}

// 0x800C60C4: the same with an offset added to the second setting
extern "C" int fn_800C60C4(int offset, int keep)
{
    int slot = lbl_8039B760[lbl_804D48C4];

    if (slot != -1) {
        float zoom = lbl_8044FE00[slot].camera->unk40;

        if (lbl_804D4084 != 0) {
            zoom *= 2.0f;
        }
        CameraSlotRange(slot, zoom, offset);
        CameraSlotApply(slot, keep);
        return 1;
    }
    return 0;
}

// 0x800C6200: the frustum of the current view
extern "C" void fn_800C6200(float* frustum)
{
    fn_800097B4();
    float farDist = fn_80009398(-2.0f, 9);
    float nearDist = fn_80009398(-2.0f, 2);
    float aspect = gAspectScale;
    Vec3 up;
    Vec3 side;
    Vec3Put(&up, 0.0f, 1.0f, 0.0f);
    Vec3Put(&side, 0.0f, 0.0f, 1.0f);
    CameraObj* cam = ActiveCameraGet();
    CameraView m;
    m.rot = cam->view.rot;
    m.pos = cam->view.pos;
    fn_800A0100(&m);
    fn_800A0094(&up, &up);
    fn_800A0094(&side, &side);
    ViewFrustumUpdate(frustum, (Vec3*)m.pos.v, &side, &up, nearDist, aspect, 1.0f, farDist);
}

// 0x800C63A0: a view's field of view
extern "C" float fn_800C63A0(int view)
{
    if (lbl_8039B760[view] != -1) {
        return lbl_8044FE00[lbl_8039B760[view]].camera->fov;
    }
    return 0.0f;
}

// 0x800C63D8: the current view's field of view
extern "C" float fn_800C63D8()
{
    if (lbl_8039B760[lbl_804D48C4] != -1) {
        return lbl_8044FE00[lbl_8039B760[lbl_804D48C4]].camera->fov;
    }
    return 0.0f;
}

// 0x800C6414: a view's camera or null
extern "C" CameraObj* fn_800C6414(int view)
{
    if (lbl_8039B760[view] != -1) {
        return lbl_8044FE00[lbl_8039B760[view]].camera;
    }
    return 0;
}

// 0x800C6448: the active camera (the shared one when gCamLetterbox is set)
extern "C" CameraObj* fn_800C6448()
{
    return ActiveCameraGet();
}

// 0x800C64AC: the current view's camera or null
extern "C" CameraObj* fn_800C64AC()
{
    if (lbl_8039B760[lbl_804D48C4] != -1) {
        return lbl_8044FE00[lbl_8039B760[lbl_804D48C4]].camera;
    }
    return 0;
}

// 0x800C64E4: the current view's slot
extern "C" int fn_800C64E4()
{
    return lbl_8039B760[lbl_804D48C4];
}

// 0x800C64FC: a view's slot
extern "C" int fn_800C64FC(int view)
{
    return lbl_8039B760[view];
}

// 0x800C6510: a slot's camera or null
extern "C" CameraObj* fn_800C6510(int slot)
{
    if (slot > -1) {
        return lbl_8044FE00[slot].camera;
    }
    return 0;
}

// 0x800C6534
extern "C" void fn_800C6534(float v)
{
    lbl_804D48AC = v;
}

// 0x800C653C
extern "C" void fn_800C653C(int a, int b, int c)
{
    lbl_804D48B8 = a;
    lbl_804D48BC = b;
    lbl_804D48C0 = c;
}

// 0x800C654C
extern "C" void fn_800C654C(float a, float b)
{
    lbl_804D48B0 = a;
    lbl_804D48B4 = b;
}

// 0x800C6558
extern "C" void fn_800C6558(float v)
{
    lbl_804D48A8 = v;
}

// An actor, as far as the target-tracking code needs it (offsets only).
struct TargetPoint {
    int x;  // 0x24
    int y;  // 0x28
    int z;  // 0x2c
};
struct Actor {
    char pad0[0x84];
    float pos[3];       // 0x84
    char pad90[0x218 - 0x90];
    int unk218;         // 0x218
    int unk21C;         // 0x21c
    int targetMode;     // 0x220
    int unk224;         // 0x224
    int unk228;         // 0x228
    union {
        float point[3]; // 0x22c  mode 1: a point
        TargetPoint* target;  // mode 2: a target object (the point is at +0x24)
    };
    int unk238;         // 0x238
    int unk23C;         // 0x23c
};

// Takes a slot out of its view's list; true when it was found (or the list ran out).
static inline int SlotUnlink(int slot, int view)
{
    int cur = lbl_8039B760[view];
    int found;

    if (cur == -1) {
        found = 0;
    } else if (slot == cur) {
        lbl_8039B760[view] = lbl_8044FE00[slot].next[view];
        found = 1;
    } else {
        int n;

        do {
            n = lbl_8044FE00[cur].next[view];
            if (slot == n) {
                lbl_8044FE00[cur].next[view] = lbl_8044FE00[slot].next[view];
                found = 1;
                goto done;
            }
            cur = n;
        } while (n != -1);
        found = 1;
    }
done:
    return found;
}

// Appends a slot to the end of a view's list.
static inline void SlotAppend(int slot, int view)
{
    int cur = lbl_8039B760[view];

    lbl_8044FE00[slot].next[view] = -1;
    if (cur != -1) {
        int prev;

        do {
            prev = cur;
            cur = lbl_8044FE00[prev].next[view];
        } while (lbl_8044FE00[prev].next[view] != -1);
        lbl_8044FE00[prev].next[view] = slot;
        return;
    }
    lbl_8039B760[view] = slot;
}

// 0x800C6560: moves a slot to the end of a view's list
extern "C" void fn_800C6560(int slot, int view)
{
    if (slot < 0) {
        return;
    }
    if (!SlotUnlink(slot, view)) {
        return;
    }
    SlotAppend(slot, view);
}

// 0x800C6664: moves a slot to the end of its own view's list
extern "C" void fn_800C6664(int slot)
{
    int view;

    if (slot < 0) {
        return;
    }
    view = lbl_8044FE00[slot].view;
    if (slot < 0) {
        return;
    }
    if (!SlotUnlink(slot, view)) {
        return;
    }
    SlotAppend(slot, view);
}

// 0x800C6760: moves a slot to the front of a view's list
extern "C" void fn_800C6760(int slot, int view)
{
    if (slot < 0) {
        return;
    }
    if (SlotUnlink(slot, view)) {
        int head = lbl_8039B760[view];

        lbl_8039B760[view] = slot;
        lbl_8044FE00[slot].next[view] = head;
    }
}

// 0x800C6834: moves a slot to the front of its own view's list
extern "C" void fn_800C6834(int slot)
{
    int view;

    if (slot < 0) {
        return;
    }
    view = lbl_8044FE00[slot].view;
    if (slot < 0) {
        return;
    }
    if (SlotUnlink(slot, view)) {
        int head = lbl_8039B760[view];

        lbl_8039B760[view] = slot;
        lbl_8044FE00[slot].next[view] = head;
    }
}

// 0x800C6900: frees a slot
extern "C" void fn_800C6900(int slot)
{
    int view;
    int cur;

    if (slot > -1) {
        view = lbl_8044FE00[slot].view;
        cur = lbl_8039B760[view];
        if (cur != -1) {
            if (slot == cur) {
                lbl_8039B760[view] = lbl_8044FE00[slot].next[view];
            } else {
                int prev;

                do {
                    prev = cur;
                    cur = lbl_8044FE00[prev].next[view];
                    if (slot == cur) {
                        lbl_8044FE00[prev].next[view] = lbl_8044FE00[slot].next[view];
                        break;
                    }
                } while (cur != -1);
            }
        }
        lbl_8044FE00[slot].next[0] = lbl_804D2BA0;
        lbl_804D2BA0 = slot;
        lbl_8044FE00[slot].next[1] = -1;
        lbl_8044FE00[slot].next[2] = -1;
        lbl_8044FE00[slot].next[3] = -1;
    }
}

// Fills in a freshly allocated camera slot.
static inline void SlotInit(CameraObj* cam, int slot, void (*update)(float, CameraObj*, int),
                            void (*callback)(CameraObj*, int, int, int, int))
{
    int* c = (int*)cam;

    LinkInfoInit(cam);
    c[0x30 / 4] = 0;
    *(float*)&c[0x34 / 4] = lbl_804D48A8;
    *(float*)&c[0x40 / 4] = lbl_804D48AC;
    *(float*)&c[0x44 / 4] = lbl_804D48B0;
    *(float*)&c[0x48 / 4] = lbl_804D48B4;
    c[0x4c / 4] = lbl_804D48B8;
    c[0x50 / 4] = lbl_804D48BC;
    c[0x54 / 4] = lbl_804D48C0;
    c[0x58 / 4] = -1;
    lbl_8044FE00[slot].camera = cam;
    lbl_8044FE00[slot].update = update;
    lbl_8044FE00[slot].callback = callback;
}

// 0x800C69B8: allocates a camera slot on view 0
extern "C" int fn_800C69B8(CameraObj* cam, void (*update)(float, CameraObj*, int),
                           void (*callback)(CameraObj*, int, int, int, int))
{
    int slot = lbl_804D2BA0;
    int head = lbl_8039B760[0];

    if (slot == -1) {
        slot = -1;
    } else {
        int next = lbl_8044FE00[slot].next[0];
        int isEmpty = head == -1;

        lbl_8044FE00[slot].view = 0;
        lbl_804D2BA0 = next;
        lbl_8044FE00[slot].next[0] = -1;
        if (isEmpty) {
            lbl_8039B760[0] = slot;
        } else {
            int prev;

            do {
                prev = head;
                head = lbl_8044FE00[prev].next[0];
            } while (lbl_8044FE00[prev].next[0] != -1);
            lbl_8044FE00[prev].next[0] = slot;
        }
    }
    if (slot != -1) {
        SlotInit(cam, slot, update, callback);
    }
    return slot;
}

// 0x800C6AE8: allocates a camera slot on the given view
extern "C" int fn_800C6AE8(CameraObj* cam, void (*update)(float, CameraObj*, int),
                           void (*callback)(CameraObj*, int, int, int, int), int view)
{
    int slot = lbl_804D2BA0;

    if (slot == -1) {
        slot = -1;
    } else {
        int head = lbl_8039B760[view];
        int next = lbl_8044FE00[slot].next[0];

        lbl_8044FE00[slot].view = view;
        lbl_804D2BA0 = next;
        lbl_8044FE00[slot].next[view] = -1;
        if (head == -1) {
            lbl_8039B760[view] = slot;
        } else {
            int prev;

            do {
                prev = head;
                head = lbl_8044FE00[prev].next[view];
            } while (lbl_8044FE00[prev].next[view] != -1);
            lbl_8044FE00[prev].next[view] = slot;
        }
    }
    if (slot != -1) {
        SlotInit(cam, slot, update, callback);
    }
    return slot;
}

// 0x800C6C28: runs every view's camera updates
extern "C" void fn_800C6C28(float dt)
{
    int next;
    int cur;
    int view;
    float now = fn_802A1DA4();

    for (view = 0; view < 4; view++) {
        cur = lbl_8039B760[view];
        while (cur != -1) {
            next = lbl_8044FE00[cur].next[view];
            if (lbl_8044FE00[cur].update != 0 && now != lbl_8044FE00[cur].lastTime) {
                lbl_8044FE00[cur].update(dt, lbl_8044FE00[cur].camera, lbl_8039B760[view] == cur ? 1 : 0);
                lbl_8044FE00[cur].lastTime = now;
            }
            cur = next;
        }
    }
}

// 0x800C6D08: runs one slot's camera update
// Parameter order (int slot, float dt): ints and floats use separate argument
// registers (r3 / f1), so either order gives the same ABI; retail copies r3
// before touching f1, which matches slot being declared first.
extern "C" void fn_800C6D08(int slot, float dt)
{
    float now = fn_802A1DA4();

    if (slot > -1 && slot < 0x80) {
        if (lbl_8044FE00[slot].update != 0 && now != lbl_8044FE00[slot].lastTime) {
            lbl_8044FE00[slot].update(dt, lbl_8044FE00[slot].camera, lbl_8039B760[lbl_804D48C4] == slot ? 1 : 0);
            lbl_8044FE00[slot].lastTime = now;
        }
    }
}

// 0x800C6DD4: empty
extern "C" void fn_800C6DD4()
{
}

// 0x800C6DD8: resets the camera slots into one free list
extern "C" void fn_800C6DD8()
{
    int i;

    lbl_804D48A8 = 50.0f;
    lbl_804D48AC = 24000.0f;
    lbl_804D48B0 = 20000.0f;
    lbl_804D48B4 = 24000.0f;
    lbl_804D48B8 = 0;
    lbl_804D48BC = 0;
    lbl_804D48C0 = 0;
    lbl_804D48C4 = 0;
    lbl_804D48C8 = 0;
    for (i = 0; i < 0x7f; i++) {
        lbl_8044FE00[i].next[0] = i + 1;
        lbl_8044FE00[i].next[1] = -1;
        lbl_8044FE00[i].next[2] = -1;
        lbl_8044FE00[i].next[3] = -1;
    }
    lbl_8044FE00[i].next[0] = -1;
    lbl_8044FE00[i].next[1] = -1;
    lbl_8039B760[0] = -1;
    lbl_8044FE00[i].next[2] = -1;
    lbl_8044FE00[i].next[3] = -1;
    lbl_804D2BA0 = 0;
    lbl_8039B760[1] = -1;
    lbl_8039B760[2] = -1;
    lbl_8039B760[3] = -1;
}

//@@800C6E88
// Empty hook (called from u_800F73C8).
extern "C" void fn_800C6E88(void) {
}
//@@end
