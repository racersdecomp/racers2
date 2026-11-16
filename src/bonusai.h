#ifndef BONUSAI_H
#define BONUSAI_H

#include "objectlist.h"
#include "terrain.h"
#include "camera.h"
#include "gameview.h"

// Unit 0x454be0 - 0x455ae0: an AI-controlled object (the factory name is "cBonusAIObject"). It
// drives a car (+0x58) along a path (+0x68). All member names below are guesses.

// The body sub-object embedded at +0x58 of a mobile object (cMobileBody-like).
class cBonusAIBody {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14();     // position
	virtual sMatrix33* VTable0x18(); // rotation matrix
	virtual sQuat* VTable0x1c();     // rotation
	virtual void VTable0x20(void* p_a);
	virtual void VTable0x24(void* p_a);
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
};

// Object at car+0x1bc (virtuals 0x5c / 0x60 take a pointer and a flag).
class cBonusAIAux {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c(sVec3* p_a, int p_b);
	virtual void VTable0x60(sVec3* p_a, int p_b);
};

// The car, a cObject with a body at +0x58. Only the virtuals used here are named.
class cBonusAICar : public cObject {
public:
	virtual void VTable0x50();
	virtual void VTable0x54(float p_a);

	cBonusAIBody m_body;           // 0x58
	char m_unk0x5c[0x118 - 0x5c];  // 0x5c
	sVec3 m_unk0x118;              // 0x118
	char m_unk0x124[0x1bc - 0x124]; // 0x124
	cBonusAIAux* m_unk0x1bc;       // 0x1bc
	char m_unk0x1c0[0x1d8 - 0x1c0]; // 0x1c0
	int m_unk0x1d8;                // 0x1d8 nonzero while the car cannot steer (resets the steering timer)
};

// One node of a path, 0x24 bytes.
struct sBonusAINode {
	sVec3 m_pos;     // 0x00
	sVec3 m_dir;     // 0x0c
	float m_unk0x18; // 0x18
	float m_unk0x1c; // 0x1c
	float m_unk0x20; // 0x20
};

// A path; the nodes start at +0xa8.
struct sBonusAITrack {
	char m_unk0x00[0xa8];
	sBonusAINode m_nodes[1]; // 0xa8
};

// Path follower at +0x60.
class cBonusAIPaths {
public:
	void FUN_004b6230(sBonusAITrack** p_track, int* p_index, sVec3* p_pos, sVec3* p_dir, int p_a, int p_b, int p_c);
	void FUN_004b6930(sBonusAITrack** p_track, int* p_index, sVec3* p_pos);
	void FUN_004b67f0(sBonusAITrack** p_track, int* p_index, sVec3* p_pos, int p_forward, sVec3* p_out, int p_a6, sVec3 p_dir);

	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
	sBonusAITrack* m_unk0x5c; // 0x5c
};

// Four bytes of control state (0x5c..0x5f of the object): two flag bytes and two axes.
struct sBonusAIInput {
	sBonusAIInput()
	{
		for (int i = 0; i < 2; i++) {
			FUN_inline_SetAxis(i, 0.0f);
		}
		m_unk0x00 = 0;
		*((unsigned char*) this + 1) = 0;
	}
	void SetBit0(int p_v)
	{
		if (p_v) {
			m_bit0 = 1;
		}
		else {
			m_bit0 = 0;
		}
	}
	void SetBit1(int p_v)
	{
		if (p_v) {
			m_bit1 = 1;
		}
		else {
			m_bit1 = 0;
		}
	}
	void SetBit2(int p_v)
	{
		if (p_v) {
			m_bit2 = 1;
		}
		else {
			m_bit2 = 0;
		}
	}
	// 0x448750 (camera.h sUnk0x448750: the same input record)
	void FUN_inline_SetAxis(int p_index, float p_value) { ((sUnk0x448750*) this)->FUN_00448750(p_index, p_value); }

	unsigned char m_unk0x00;      // 0x00
	union {
		unsigned char m_flags;    // 0x01
		struct {
			unsigned char m_bit0 : 1;
			unsigned char m_bit1 : 1;
			unsigned char m_bit2 : 1;
		};
	};
	unsigned char m_unk0x02;      // 0x02
	unsigned char m_unk0x03;      // 0x03
};

struct sBonusAIPlayer {
	char m_unk0x00[0x1e8];
	cObject* m_unk0x1e8; // 0x1e8
};

// The game state at 0x53e3c0: sGameState (terrain.h); the player at 0x28 is read as an sBonusAIPlayer.
// g_unk0x5790d4 (frame time): stubs.h; g_unk0x572f94: gameview.h.

// SIZE 0x2b4
// VTABLE: LEGORACERS2 0x531fd4
class cBonusAIObject : public cObject {
public:
	cBonusAIObject(sObjectDesc* p_desc);
	virtual ~cBonusAIObject() { s_count--; } // 0x454d40 (scalar deleting destructor, not annotated)

	virtual void FUN_004a2f10(); // 0x455d60 (not in this unit)
	virtual int VTable0x18(float p_time);
	virtual void VTable0x50();
	virtual int VTable0x54() { return sizeof(*this); } // 0x41c3f0 (the size, shared with cFrontEnd's)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x58() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x5c() {}
	virtual void VTable0x60();
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void VTable0x64(int p_a, int p_b) {}
	virtual void VTable0x68();   // 0x4534b0
	virtual void VTable0x6c();   // 0x455d10

	void FUN_00455070(float p_time);
	void FUN_004554e0();
	void FUN_00455610(float p_time);
	void FUN_004557a0();
	void FUN_004b6fa0();
	int FUN_004b73d0(sVec3* p_a, sVec3* p_b, sVec3* p_c);

	cBonusAICar* m_unk0x58;          // 0x58
	sBonusAIInput m_unk0x5c;         // 0x5c
	cBonusAIPaths* m_unk0x60;        // 0x60
	char m_unk0x64[4];               // 0x64
	sBonusAITrack* m_unk0x68;        // 0x68
	int m_unk0x6c;                   // 0x6c
	float m_unk0x70;                 // 0x70
	char m_unk0x74[0x1f8 - 0x74];    // 0x74
	int m_unk0x1f8;                  // 0x1f8
	sVec3 m_unk0x1fc;                // 0x1fc
	sQuat m_unk0x208;                // 0x208
	char m_unk0x218[0x254 - 0x218];  // 0x218
	float m_unk0x254;                // 0x254
	float m_unk0x258;                // 0x258
	float m_unk0x25c;                // 0x25c
	int m_unk0x260;                  // 0x260
	float m_unk0x264;                // 0x264
	float m_unk0x268;                 // 0x268
	int m_unk0x26c;                  // 0x26c
	char m_unk0x270[0x278 - 0x270];  // 0x270
	sVec3 m_unk0x278;                // 0x278
	cBonusAIBody* m_unk0x284;        // 0x284
	char m_unk0x288[0x2a8 - 0x288];  // 0x288
	int m_unk0x2a8;                  // 0x2a8
	float m_unk0x2ac;                // 0x2ac
	float m_unk0x2b0;                // 0x2b0

	static int s_count; // 0x56f7c0
};

#endif // BONUSAI_H
