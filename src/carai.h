#ifndef CARAI_H
#define CARAI_H

#include "objectlist.h"
#include "random.h"
#include "aiinput.h"
#include "aicommon.h"
#include "aitrack.h"
#include "aicontroller.h"

// Unit 0x455ae0 - 0x4597b0: an AI-controlled car (the factory name is "cCarAIObject"). A sibling
// of cBonusAIObject (0x454be0): it drives a car (+0x58) along a path (+0x68). All member names
// below are guesses.

// The body sub-object embedded at +0x58 of a mobile object.
class cCarAIBody {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14(); // position
	virtual sMatrix33* VTable0x18(); // rotation matrix
	virtual sQuat* VTable0x1c();     // rotation
	virtual void VTable0x20(sVec3* p_pos);  // set the position
	virtual void VTable0x24(sQuat* p_rot);  // set the rotation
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

// The car, a cObject with a body at +0x58.
class cCarAICar : public cObject {
public:
	virtual int VTable0x50();           // 0x50
	virtual void VTable0x54(float p_time); // 0x54: advance the car
	void FUN_00444960();                // 0x444960

	cCarAIBody m_body;              // 0x58
	char m_unk0x5c[0x118 - 0x5c];   // 0x5c
	sVec3 m_unk0x118;               // 0x118 velocity
	char m_unk0x124[0x1bc - 0x124]; // 0x124
	cAIEntity* m_unk0x1bc;          // 0x1bc
};

// One node of a path, 0x24 bytes.
struct sCarAINode {
	sVec3 m_pos;     // 0x00
	sVec3 m_dir;     // 0x0c
	float m_unk0x18; // 0x18
	float m_unk0x1c; // 0x1c
	float m_unk0x20; // 0x20
};

// A path; the nodes start at +0xa8.
struct sCarAITrack {
	char m_unk0x00[0xa4];
	float m_unk0xa4;
	sCarAINode m_nodes[1]; // 0xa8
};

// Path follower at +0x60.
class cCarAIPaths {
public:
	// = cAISupervisor (aitrack.h, r9 cluster); sCarAITrack is its cAISection.
	cAISupervisor* FUN_inline_Sup() { return (cAISupervisor*) this; }
	void FUN_004b6930(sCarAITrack** p_track, int* p_index, sVec3* p_pos)
	{
		FUN_inline_Sup()->FUN_004b6930((cAISection**) p_track, p_index, (float*) p_pos);
	}
	void FUN_004b67f0(sCarAITrack** p_track, int* p_index, sVec3* p_pos, int p_dir, sVec3* p_out, int p_flag, sVec3 p_ref)
	{
		FUN_inline_Sup()->FUN_004b67f0((cAISection**) p_track, p_index, (float*) p_pos, p_dir, (float*) p_out, p_flag, p_ref);
	}
	void FUN_004b6230(sCarAITrack** p_track, int* p_index, sVec3* p_pos, sVec3* p_dir, int p_a, int p_b, int p_c)
	{
		FUN_inline_Sup()->FUN_004b6230((cAISection**) p_track, p_index, (float*) p_pos, (float*) p_dir, p_a, p_b, p_c);
	}
	int FUN_004b6a60(sCarAITrack* p_a, int p_ia, sCarAITrack* p_b, int p_ib, int p_dir, int p_flag)
	{
		return FUN_inline_Sup()->FUN_004b6a60((cAISection*) p_a, p_ia, (cAISection*) p_b, p_ib, p_dir, p_flag);
	}

	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
};

// Record passed to the event hub: an object and a code.
struct sCarAIEventRecord {
	cAIEntity* m_unk0x00; // 0x00
	int m_unk0x04;        // 0x04
};

// One entry of the list of nearby objects at +0x74 (12 bytes).
class cCarAIOther {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14(); // position
	virtual sMatrix33* VTable0x18(); // rotation matrix

	cObject* m_unk0x04; // 0x04
};

struct sCarAINear {
	float m_unk0x00;        // 0x00
	float m_unk0x04;        // 0x04
	cCarAIOther* m_unk0x08; // 0x08
};


// SIZE 0x32c
// VTABLE: LEGORACERS2 0x532180
class cCarAIObject : public cObject {
public:
	cCarAIObject(sObjectDesc* p_desc);
	virtual ~cCarAIObject() { s_count--; } // 0x455d20 (scalar deleting destructor)

	virtual void FUN_004a2f10();                 // 0x455d60
	virtual int VTable0x18(float p_time);        // 0x4560f0
	virtual void VTable0x50();                   // 0x455d80
	virtual int VTable0x54();                    // 0x455ce0
	virtual void VTable0x58();                   // 0x458cf0
	virtual void VTable0x5c();                   // 0x456010
	virtual void VTable0x60();                   // 0x4586b0 (puts the car back on the track)
	virtual void VTable0x64(sVec3* p_a, sVec3* p_b); // 0x4594f0
	virtual void VTable0x68();                   // 0x455cf0
	virtual int VTable0x6c();                    // 0x455d10

	void FUN_00458d70();
	void FUN_00458dc0(cAIEntity* p_aux);
	void FUN_00458e70(int p_flag);
	void FUN_00458e60(int p_flag);
	void FUN_00458fc0(int p_flag);
	void FUN_00458fe0(int p_flag);
	void FUN_00459040(int p_flag);
	void FUN_004590b0(int p_flag);
	void FUN_00459160(int p_flag);
	void FUN_00459180();
	int FUN_00458680();   // ignores this
	void FUN_00458540();
	void FUN_00458be0();
	void FUN_004595c0(float p_time);
	int FUN_00457ab0();
	void FUN_00456a00(float p_time);
	void FUN_00457260();
	void FUN_00457430();
	void FUN_004577b0();
	int FUN_00457dd0();
	int FUN_00458160();
	int FUN_00458340();
	void FUN_00458a70(float p_time);

	// cAIAgent's members 0x4b6fa0 / 0x4b7250 / 0x4b73d0 (aitrack.cpp). This class shares cAIAgent's layout up to 0x2a8
	// but not beyond (0x2a8 is an id here), and its members 0x58 - 0x2a4 have their own names / view types: rebasing
	// it onto a common 0x2a8 base (split out of cAIAgent) means renaming them in carai.cpp. Until then: forwarders.
	void FUN_004b6fa0() { ((sAIAgent*) this)->FUN_004b6fa0(); }
	float FUN_004b7250(sVec3* p_pos, float p_radius) { return ((sAIAgent*) this)->FUN_004b7250(p_pos, p_radius); }
	int FUN_004b73d0(sVec3* p_a, sVec3* p_b, sVec3* p_c) { return ((sAIAgent*) this)->FUN_004b73d0(p_a, p_b, p_c); }
	void FUN_00457670(float p_time);
	void FUN_00459460();

	cCarAICar* m_unk0x58;            // 0x58
	sAIInput m_unk0x5c;                // 0x5c
	cCarAIPaths* m_unk0x60;          // 0x60
	char m_unk0x64[4];               // 0x64
	sCarAITrack* m_unk0x68;          // 0x68
	int m_unk0x6c;                   // 0x6c
	float m_unk0x70;                 // 0x70
	sCarAINear m_unk0x74[32];       // 0x74 .. 0x1f4
	int m_unk0x1f4;                  // 0x1f4
	char m_unk0x1f8[4];              // 0x1f8
	sVec3 m_unk0x1fc;                // 0x1fc
	sQuat m_unk0x208;                // 0x208
	char m_unk0x218[0x240 - 0x218];  // 0x218
	float m_unk0x240;                // 0x240
	float m_unk0x244;                // 0x244
	char m_unk0x248[4];              // 0x248
	float m_unk0x24c;                // 0x24c
	float m_unk0x250;                // 0x250
	char m_unk0x254[0x26c - 0x254];  // 0x254
	int m_unk0x26c;                  // 0x26c
	int m_unk0x270;                  // 0x270
	int m_unk0x274;                  // 0x274
	sVec3 m_unk0x278;                // 0x278
	cCarAIOther* m_unk0x284;         // 0x284
	sVec3 m_unk0x288;                // 0x288
	sVec3 m_unk0x294;                // 0x294
	int m_unk0x2a0;                  // 0x2a0
	int m_unk0x2a4;                  // 0x2a4
	int m_unk0x2a8;                  // 0x2a8
	char m_unk0x2ac[4];              // 0x2ac
	int m_unk0x2b0;                  // 0x2b0
	char m_unk0x2b4[0x2bc - 0x2b4];  // 0x2b4
	int m_unk0x2bc;                  // 0x2bc
	float m_unk0x2c0;                // 0x2c0
	float m_unk0x2c4;                // 0x2c4
	int m_unk0x2c8;                  // 0x2c8
	float m_unk0x2cc;                // 0x2cc
	float m_unk0x2d0; float m_unk0x2d4;
	int m_unk0x2d8;                  // 0x2d8
	char m_unk0x2dc[4];              // 0x2dc
	float m_unk0x2e0;                // 0x2e0
	float m_unk0x2e4;                // 0x2e4
	char m_unk0x2e8[0x304 - 0x2e8];  // 0x2e8
	int m_unk0x304;                  // 0x304
	int m_unk0x308;                  // 0x308
	char m_unk0x30c[0x318 - 0x30c];  // 0x30c
	int m_unk0x318;                  // 0x318
	int m_unk0x31c;                  // 0x31c
	float m_unk0x320;                // 0x320
	char m_unk0x324[0x32c - 0x324];  // 0x324

	static int s_count; // 0x56f818
};

#endif // CARAI_H
