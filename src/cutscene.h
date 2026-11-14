#ifndef CUTSCENE_H
#define CUTSCENE_H

#include "objectlist.h"
#include "memmanager.h"
#include "overlay.h" // sObjectDescHead
#include "objflags.h"

// Unit 0x47ee30 - 0x480360: a game object (type category 7, 0xae0 bytes) that owns a time line of
// up to 256 events (sorted by time), a set of up to 8 named slots with sound handles, an array of
// 12 sub-objects and two overlay objects, and switches between four states (1 - 4). It looks like
// a cutscene / intro sequence player; the name and all member names are guesses. A global list
// (0x572e1c, count 0x572f80) holds the instances by name (0x47f820 finds or creates one).

class cCutsceneTarget;

// An event of the time line. Slot 0 executes it, slot 2 releases it, slot 3 seeks (float).
class cCutsceneEvent {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c(float p_t) = 0;

	int m_type;    // 0x04
	float m_time;  // 0x08
};

// One of the 12 sub-objects of the array at 0x6c (0x94 bytes; constructor 0x47c060, not decompiled).
class cUnk0x47c060 {
public:
	cUnk0x47c060();
	~cUnk0x47c060() {}
	void FUN_0047c090();
	void FUN_0047c1f0();
	void FUN_0047c260(cObject* p_object);
	void FUN_0047c280();
	void FUN_0047c370();
	void FUN_0047c3d0(float p_time);

	cObject* m_unk0x00;
	char m_unk0x04[0x90];
};

// Sound handle object of a slot (g_unk0x4af2f0 side); slot 0x34 is called by FUN_0047fe40.
class cUnk0x47fe40Sound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c(float p_a);
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
};

// Four ints cleared from the last to the first (0xa2c - 0xa38 of cCutscene).
struct sCutsceneZero4 {
	sCutsceneZero4()
	{
		m_i[3] = 0;
		m_i[2] = 0;
		m_i[1] = 0;
		m_i[0] = 0;
	}

	int m_i[4];
};

// SIZE 0xa8
struct sCutsceneSlot {
	sCutsceneSlot() : m_unk0xa0(0) {}

	sName24 m_name;               // 0x00
	sFileName m_file;             // 0x18
	int m_unk0x98;                // 0x98
	int m_unk0x9c;                // 0x9c
	int m_unk0xa0;                // 0xa0
	cUnk0x47fe40Sound* m_sound;   // 0xa4
};

// The state object at 0x554470 (not decompiled).
class cUnk0x554470 {
public:
	int FUN_inline_GetState() { return m_unk0x58; }
	int FUN_00427e90();
	int FUN_00427ea0();
	void FUN_00427d90(int p_a);
	void FUN_00427e40(float* p_a, int p_b, int p_c, int p_d, int p_e, int p_f);

	char m_unk0x00[0x58];
	int m_unk0x58;  // 0x58
	char m_unk0x5c[0x1c];
	class cUnk0x42b330* m_unk0x78; // 0x78
};

class cUnk0x42b330 {
public:
	unsigned int FUN_0042b330();
};

// Something with a position (0x58) and a rotation (0x64).
struct sCutscenePlaced {
	char m_unk0x00[0x58];
	sVec3 m_pos; // 0x58
	sQuat m_rot; // 0x64
};

// Sub-object at 0x58 of the camera-like object (not decompiled); slot 0x20 sets the position,
// slot 0x24 the rotation.
class cCutsceneNodeInner {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20(sVec3* p_pos);
	virtual void VTable0x24(sQuat* p_rot);
};

class cCutsceneNode : public cObject {
public:
	cCutsceneNodeInner m_inner; // 0x58
};

// Object at 0x554490 (not decompiled).
class cUnk0x554490 {
public:
	void FUN_0045fad0(float p_a);
	void FUN_00460070();
};

// Object at 0x55447c (not decompiled).
class cUnk0x55447c {
public:
	void FUN_0043b000(int p_a);
};

extern cUnk0x55447c* g_unk0x55447c;
extern float g_unk0x572b58;
extern const float g_unk0x5332d8;
extern const float g_unk0x5332dc;
extern const float g_unk0x5332e0;
extern const float g_unk0x5332e4;
extern const float g_unk0x533338;
extern const float g_unk0x52f2d0;


// The inner object of g_unk0x5544a0 (not decompiled).
class cUnk0x5544a0Inner {
public:
	void FUN_00478dd0(int p_a, int p_b);

	char m_unk0x00[0x14];
	float m_unk0x14; // 0x14
};

struct sUnk0x5544a0 {
	char m_unk0x00[0x58];
	cUnk0x5544a0Inner* m_unk0x58; // 0x58
};

// Overlay object (0xc0 bytes) held at 0xa1c / 0xa20; constructed from a static description.
class cUnk0x4d6b00 : public cObject {
public:
	cUnk0x4d6b00(sObjectDesc* p_desc);
	void FUN_004d7260(float p_a);
	void FUN_004d7270(int p_a, int p_b, int p_c, float p_d);
	void FUN_004d7300();
};

// Singleton returned by FUN_0045ba20 (constructor 0x45b920, 0x5c bytes; not decompiled): per
// player state. The index is a player number.
class cUnk0x56f988 {
public:
	void FUN_0045bc10(int p_player, int p_value);
	int FUN_0045c210(int p_value);
	void FUN_0045bca0(int p_player, float p_value);
};

cUnk0x56f988* FUN_0045ba20();

// Singleton returned by FUN_0047e360 (constructor 0x47e2f0, 0x84 bytes; not decompiled).
class cUnk0x572d08 : public cObject {
public:
	void FUN_0047e770(int p_enable);
	void FUN_0047e7c0(float p_a);
};

cUnk0x572d08* FUN_0047e360();

// Per-player data in the array g_unk0x53e3c0 (0x344 bytes each; the pointer at 0x5c is the one
// FUN_0045ba20's object is addressed with).
struct sUnk0x53e3c0Player {
	char m_unk0x00[0x5c];
	int m_unk0x5c; // 0x5c
	char m_unk0x60[0x344 - 0x60];
};

extern sUnk0x53e3c0Player* g_unk0x53e3c0;

// Flag helpers (inline in the original; they take the address of the flags word).
inline void FUN_inline_SetFlag(unsigned int* p_flags, unsigned int p_flag)
{
	if ((*p_flags & p_flag) != p_flag) {
		*p_flags |= p_flag;
	}
}

inline void FUN_inline_ClearFlag(unsigned int* p_flags, unsigned int p_flag)
{
	if (*p_flags & p_flag) {
		*p_flags &= ~p_flag;
	}
}

class cUnk0x554480 {
public:
	void FUN_004330c0(cCutsceneTarget* p_target, int p_a);
};

class cUnk0x5544a8 {
public:
	void FUN_0041de70(int p_a);
};

extern const float g_unk0x52f2f0;
extern cUnk0x554480* g_unk0x554480;
extern cUnk0x5544a8* g_unk0x5544a8;
extern int g_unk0x572f94;
extern cUnk0x554470* g_unk0x554470;
extern cUnk0x554490* g_unk0x554490;
extern sUnk0x5544a0* g_unk0x5544a0;

class cUnk0x4c55f0 {
public:
	void FUN_004c55f0(const char* p_state, int p_a);
};

// An object with an animation state holder at 0x1e4 (the model of the target; not decompiled).
class cCutsceneModel : public cObject {
public:
	char m_unk0x58[0x1e4 - 0x58];
	cUnk0x4c55f0* m_unk0x1e4; // 0x1e4
};

class cCutsceneTargetPart {
public:
	char m_unk0x00[0x64];
	cCutsceneModel* m_unk0x64; // 0x64
};

// The object the cutscene is attached to (not decompiled; a vehicle-like object, with the
// player index at 0x58). Only the parts used here are declared.
class cCutsceneTarget : public cObject {
public:
	virtual int VTable0x50();
	virtual sVec3* VTable0x54();                  // position
	virtual sQuat* VTable0x58();                  // rotation
	virtual void VTable0x5c(sVec3* p_pos, int p_flag);
	virtual void VTable0x60(sQuat* p_rot, int p_flag);
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74(int p_a);

	void FUN_004496a0(int p_a);
	void FUN_00447990();
	void FUN_00447a00();
	void FUN_0044a4c0();
	void FUN_0044a4e0();
	void FUN_0044a550(int p_a);

	int m_unk0x58;        // 0x58 player index
	char m_unk0x5c[8];
	int m_unk0x64;        // 0x64
	char m_unk0x68[0x40];
	int m_unk0xa8;        // 0xa8
	int m_unk0xac;        // 0xac
	char m_unk0xb0[0x2c];
	int m_unk0xdc;        // 0xdc
	char m_unk0xe0[0x108];
	cCutsceneNode* m_unk0x1e8;  // 0x1e8
	char m_unk0x1ec[8];
	cCutsceneTargetPart* m_unk0x1f4; // 0x1f4
};

// SIZE 0xae0
// VTABLE: LEGORACERS2 0x5332e8
class cCutscene : public cObject {
public:
	cCutscene(sFileName* p_name); // 0x47efa0
	~cCutscene();                 // 0x47f0a0

	void FUN_004a2f10();          // 0x47f0b0 slot 4: initialise
	int VTable0x18(float p_time); // 0x47f420 slot 6: update by state
	void FUN_004a2fe0();          // 0x47f330 slot 7: shut down

	int FUN_0047f4b0(float p_time);
	int FUN_0047f630(float p_time);
	int FUN_0047f6a0(float p_time);
	void FUN_0047f6e0();
	void FUN_0047f730();
	void FUN_0047fa00(cCutsceneTarget* p_target, int p_a);
	void FUN_0047fb70();
	void FUN_0047fd10();
	void FUN_0047fda0();
	void FUN_0047fe00(float p_time);
	void FUN_0047fe40(int p_slot);
	void FUN_0047fe60(float* p_time);
	void FUN_0047ff90(float p_speed);
	void FUN_00480060();
	void FUN_004800f0();
	void FUN_00480140(int p_i, int p_a, int p_b, int p_c, float p_f);
	cObject* FUN_004801a0(int p_i);
	int FUN_004801c0();
	unsigned int FUN_004801e0();
	int FUN_00480200();
	void FUN_00480210(float p_after, float p_delta);
	void FUN_00480270(float p_from, float p_to, float p_new);
	int FUN_00480300(float p_time);

	int m_state;                      // 0x58
	int m_unk0x5c;                    // 0x5c
	cCutsceneTarget* m_unk0x60;       // 0x60
	int m_unk0x64;                    // 0x64
	int m_unk0x68;                    // 0x68
	cUnk0x47c060* m_unk0x6c;          // 0x6c array of 12
	int m_unk0x70;                    // 0x70
	sCutsceneSlot m_slots[8];         // 0x74
	int m_numSlots;                   // 0x5b4
	cCutsceneEvent* m_events[0x100];  // 0x5b8
	int m_numEvents;                  // 0x9b8
	int m_nextEvent;                  // 0x9bc
	float m_endTime;                  // 0x9c0
	float m_time;                     // 0x9c4
	int m_unk0x9c8;                   // 0x9c8
	int m_unk0x9cc;                   // 0x9cc
	int m_unk0x9d0;                   // 0x9d0
	sCutscenePlaced* m_unk0x9d4;      // 0x9d4
	char m_unk0x9d8[0xc];             // 0x9d8
	sCutscenePlaced* m_unk0x9e4;      // 0x9e4
	int m_unk0x9e8;                   // 0x9e8
	int m_unk0x9ec;                   // 0x9ec
	int m_unk0x9f0;                   // 0x9f0
	sVec3 m_unk0x9f4;                 // 0x9f4
	sQuat m_unk0xa00;                 // 0xa00
	int m_unk0xa10;                   // 0xa10
	float m_unk0xa14;                 // 0xa14
	float m_unk0xa18;                 // 0xa18
	cUnk0x4d6b00* m_overlays[2];      // 0xa1c
	float m_unk0xa24[2];              // 0xa24
	sCutsceneZero4 m_unk0xa2c;        // 0xa2c
	int m_unk0xa3c;                   // 0xa3c
	sFileName m_name;                 // 0xa40
	sName24 m_unk0xac0;               // 0xac0
	int m_unk0xad8;                   // 0xad8
	int m_unk0xadc;                   // 0xadc
};

extern cCutscene* g_unk0x572e1c[]; // 0x572e1c
extern int g_unk0x572f80;          // count

cCutscene* FUN_0047f820(const char* p_name);
void FUN_0047f910(const char* p_name);
class cCutsceneTarget;
void FUN_00480340(cCutsceneTarget* p_target);
cCutscene* FUN_0047f990(const char* p_name);

#endif // CUTSCENE_H
