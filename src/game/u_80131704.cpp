// u_80131704.cpp (0x80131704-0x80131E58): the "ShotgunShell" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345C10 (ghost action header +
// "ShotgunShell"); descriptor gShotgunShellType (0x8039FFD0; callbacks FoeSpawnMsg, FoeNoMsgResult);
// ShotgunShellSpawn creates the pellets; .sdata2 0x804D79C0-0x804D79F0, .sdata 0x804D2E60-0x804D2E68.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/effect.h"

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;
        type->hash = StrHash(name);
    }
    return type->hash;
}

// The shooter (only the fields used here).
struct ShellShooter {
    u8 pad00[0x248];
    int unk248;          // 0x248
    u8 pad24C[0x340];
    int unk58C;          // 0x58C
    u8 pad590[0x16DC];
    int unk1C6C;         // 0x1C6C
    int unk1C70;         // 0x1C70
    int unk1C74;         // 0x1C74
};

// The shot being fired (message 0x14967 payload).
struct ShellShot {
    u8 pad00[0x30];
    Vec3 pos;            // 0x30
    Vec3 dir;            // 0x3C
    int unk48;           // 0x48
    float unk4C;         // 0x4C
};

struct ShellFire {
    ShellShot* shot;     // 0x00
    float speed;         // 0x04
    u8 pad08[4];
    int unk0C;           // 0x0C
    int unk10;           // 0x10
};

// Projectile spawn parameters for fn_80186A88 (0x4C bytes).
struct ShellSpawn {
    Vec3 pos;            // 0x00
    Vec3 rot;            // 0x0C
    Vec3 vel;            // 0x18
    u8 pad24[0x28];
};

// Reply of message 0x400.
struct ShellQuery {
    ShellShooter* shooter;  // 0x00
    int unk04[5];
    u32 flags;           // 0x18
    int unk1C;
};

extern "C" {
int rand(void);
int SendMsg(u32 to, int msg, void* data);
void fn_800E1098(Vec3* out, Vec3* in, float length);
void fn_8016D440(Vec3* out, Vec3* in);
void fn_8016D4EC(Vec3* out, Vec3* in);
void fn_800C5E00(int, int, int, int, int);
void fn_800E1BD8(int, int, int, int, int);
void fn_800B4C50(Vec3* pos, u32 id, int a, int b, float f1, float f2);
void fn_80186A88(int owner, ShellSpawn* spawn, u32 id, int a, int state, float f);
}
int Fn80175D60(u32 a);
Vec3* PlayerGetGunVec(void* owner);

int gShotgunShellPellets = 8;     // 0x804D2E60
float gShotgunShellJitter = 0.09f;  // 0x804D2E64

int FoeNoMsgResult();
int FoeSpawnMsg(int* p, int msg, u32 param, int* extra);

typedef int (*EffectMsgFn)(EffectObj* obj, int msg, int arg, void* data, float dt);
typedef unsigned long (*EffectQueryFn)(EffectObj* obj, int msg);

EffectType gShotgunShellType = {
    "ShotgunShell", 0, {0, 0, 0}, 0, 0, (EffectMsgFn)FoeSpawnMsg, (EffectQueryFn)FoeNoMsgResult, 0, 0, 0,
};

void ShotgunShellSpawn(u32 id, int mode, ShellFire* fire, int owner);

int FoeNoMsgResult() {
    return 0x3DA260F7;
}

int FoeSpawnMsg(int* p, int msg, u32 param, int* extra) {
    int v = Fn80175D60(param);
    switch (msg) {
    case 0x14967:
        ShotgunShellSpawn(param, v, (ShellFire*)extra, *p);
        return 1;
    }
    return 0;
}

void ShotgunShellSpawn(u32 id, int mode, ShellFire* fire, int owner) {
    EffectType* type = &gShotgunShellType;
    ShellShot* shot;
    ShellSpawn spawn;
    Vec3 rot;
    Vec3 dir;
    Vec3 d;
    int i;

    EffectTypeHash(type);
    shot = fire->shot;
    memset(&spawn, 0, sizeof(ShellSpawn));
    spawn.pos = shot->pos;
    if ((id & 0xFF000000) == 0x13000000) {
        float z = rand() / 32767.0f;
        d.x = rand() / 32767.0f;
        d.y = 0.0f;
        d.z = z;
        fn_800E1098(&d, &d, gShotgunShellJitter);
        if (rand() % 2) {
            shot->dir.x += d.x;
        } else {
            shot->dir.x -= d.x;
        }
        if (rand() % 2) {
            shot->dir.z += d.z;
        } else {
            shot->dir.z -= d.z;
        }
    }
    fn_8016D440(&rot, &shot->dir);
    spawn.rot = rot;
    fn_800E1098(&spawn.vel, &shot->dir, fire->speed);
    fn_80186A88(owner, &spawn, id, shot->unk48, 0, shot->unk4C);

    for (i = 0; i < gShotgunShellPellets / 2; i++) {
        fn_8016D440(&dir, &shot->dir);
        {
            float z = rand() / 32767.0f;
            d.x = rand() / 32767.0f;
            d.y = 0.0f;
            d.z = z;
        }
        fn_800E1098(&d, &d, 360.0f * ((float)(rand() % 60) - 30.0f) / 4096.0f);
        if (rand() % 2) {
            dir.z += d.x;
        } else {
            dir.z -= d.x;
        }
        if (rand() % 2) {
            dir.x += d.z;
        } else {
            dir.x -= d.z;
        }
        fn_8016D4EC(&spawn.vel, &dir);
        fn_800E1098(&spawn.vel, &spawn.vel, fire->speed);
        fn_80186A88(owner, &spawn, id, shot->unk48, 7, shot->unk4C);
    }

    for (i = 0; i < gShotgunShellPellets / 2; i++) {
        float a;

        fn_8016D440(&dir, &shot->dir);
        {
            float z = rand() / 32767.0f;
            d.x = rand() / 32767.0f;
            d.y = 0.0f;
            d.z = z;
        }
        a = (float)(rand() % 60) - 30.0f;
        if (a < 0.0f) {
            a -= 25.0f;
        } else {
            a += 25.0f;
        }
        fn_800E1098(&d, &d, 360.0f * a / 4096.0f);
        if (rand() % 2) {
            dir.z += d.x;
        } else {
            dir.z -= d.x;
        }
        if (rand() % 2) {
            dir.x += d.z;
        } else {
            dir.x -= d.z;
        }
        fn_8016D4EC(&spawn.vel, &dir);
        fn_800E1098(&spawn.vel, &spawn.vel, fire->speed);
        fn_80186A88(owner, &spawn, id, shot->unk48, 7, 1.0f);
    }

    if (mode == 0) {
        ShellQuery q;
        ShellShooter* t;
        Vec3* gun;

        SendMsg(id, 0x400, &q);
        t = q.shooter;
        gun = PlayerGetGunVec(t);
        {
            float x = gun->x;
            float y = gun->y;
            float z = gun->z;
            x *= 1000.0f;
            y *= 1000.0f;
            z *= 1000.0f;
            spawn.vel.x += x;
            spawn.vel.y += y;
            spawn.vel.z += z;
        }
        if (t->unk1C6C == 0) {
            fn_800C5E00(t->unk248, 1, fire->unk0C, fire->unk10, 0);
        } else {
            fn_800C5E00(t->unk248, 1, t->unk1C70, t->unk1C74, 0);
        }
        fn_800E1BD8(t->unk58C, 1, 200, 1000, 1000);
        if (q.flags & 2) {
            fn_800B4C50(&shot->pos, id, 1, 0, 1000.0f, 32000.0f);
        }
    }
}
