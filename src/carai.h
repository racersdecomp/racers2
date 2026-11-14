#ifndef CARAI_H
#define CARAI_H

#include "objectlist.h"
#include "random.h"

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
};

// Object at car+0x1bc.
class cCarAIAux {
public:
	char m_unk0x00[0x180];
	int m_unk0x180; // 0x180
	char m_unk0x184[0x190 - 0x184];
	float m_unk0x190; // 0x190
};

// The car, a cObject with a body at +0x58.
class cCarAICar : public cObject {
public:
	cCarAIBody m_body;              // 0x58
	char m_unk0x5c[0x1bc - 0x5c];   // 0x5c
	cCarAIAux* m_unk0x1bc;          // 0x1bc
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
	char m_unk0x00[0xa8];
	sCarAINode m_nodes[1]; // 0xa8
};

// Path follower at +0x60.
class cCarAIPaths {
public:
	void FUN_004b6930(sCarAITrack** p_track, int* p_index, sVec3* p_pos);

	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58
};

// Four bytes of control state (0x5c..0x5f of the object): the flag byte at +1 is written through
// separate one-bit setters (direct bitfield assignments would merge into one read-modify-write).
struct sCarAIInput {
	void SetBit3(int p_v)
	{
		if (p_v) {
			m_bit3 = 1;
		}
		else {
			m_bit3 = 0;
		}
	}
	void SetBit4(int p_v)
	{
		if (p_v) {
			m_bit4 = 1;
		}
		else {
			m_bit4 = 0;
		}
	}

	unsigned char m_unk0x00;         // 0x00
	union {
		unsigned char m_flags;       // 0x01
		struct {
			unsigned char m_bit0 : 1;
			unsigned char m_bit1 : 1;
			unsigned char m_bit2 : 1;
			unsigned char m_bit3 : 1;
			unsigned char m_bit4 : 1;
		};
	};
	unsigned char m_unk0x02;         // 0x02
	unsigned char m_unk0x03;         // 0x03
};

// Record passed to the event hub: an object and a code.
struct sCarAIEventRecord {
	cCarAIAux* m_unk0x00; // 0x00
	int m_unk0x04;        // 0x04
};

// The mode-4 object at 0x554474 (only +0x58 is used here).
struct sCarAIMode {
	char m_unk0x00[0x58];
	int m_unk0x58; // 0x58
};

extern int g_unk0x554450; // current game mode
extern sCarAIMode* g_unk0x554474;

// One entry of the list of nearby objects at +0x74 (12 bytes).
class cCarAIOther {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14(); // position

	cObject* m_unk0x04; // 0x04
};

struct sCarAINear {
	float m_unk0x00;        // 0x00
	int m_unk0x04;          // 0x04
	cCarAIOther* m_unk0x08; // 0x08
};

// Listener list at 0x5544a4 and the object at 0x5544b4 (virtual 0x3c takes a name and a pointer
// to a two-int record).
class cCarAIEvents {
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
	virtual void VTable0x3c(sName24* p_name, void* p_data);

	cCarAIAux* FUN_00490130(void* p_key); // look up (by key) an entry of the table at +0x19c
};

extern cCarAIEvents* g_unk0x5544a4;
extern sName24 g_unk0x576ff8;
extern sName24 g_unk0x577010;

// The game state object that 0x53e3c0 points at. Only the used fields are named.
struct sCarAIGame {
	char m_unk0x00[8];
	int m_unk0x08;  // 0x08
	int m_unk0x0c;  // 0x0c
	int m_unk0x10;  // 0x10
};

extern sCarAIGame* g_unk0x53e3c0;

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
	virtual void VTable0x60();                   // 0x4586b0
	virtual void VTable0x64(sVec3* p_a, sVec3* p_b); // 0x4594f0
	virtual void VTable0x68();                   // 0x455cf0
	virtual int VTable0x6c();                    // 0x455d10

	void FUN_00458d70();
	void FUN_00458dc0(cCarAIAux* p_aux);
	void FUN_00458e70(int p_flag);
	void FUN_00458e60(int p_flag);
	void FUN_00458fc0(int p_flag);
	void FUN_00458fe0(int p_flag);
	void FUN_00459040(int p_flag);
	void FUN_004590b0(int p_flag);
	void FUN_00459160(int p_flag);
	void FUN_00459180(int p_flag);
	void FUN_00458540();
	void FUN_00458be0();
	void FUN_00459460();

	cCarAICar* m_unk0x58;            // 0x58
	sCarAIInput m_unk0x5c;           // 0x5c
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
	char m_unk0x218[0x244 - 0x218];  // 0x218
	float m_unk0x244;                // 0x244
	char m_unk0x248[4];              // 0x248
	float m_unk0x24c;                // 0x24c
	char m_unk0x250[0x26c - 0x250];  // 0x250
	int m_unk0x26c;                  // 0x26c
	int m_unk0x270;                  // 0x270
	int m_unk0x274;                  // 0x274
	char m_unk0x278[0x284 - 0x278];  // 0x278
	int m_unk0x284;                  // 0x284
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
	char m_unk0x2c4[4];              // 0x2c4
	int m_unk0x2c8;                  // 0x2c8
	char m_unk0x2cc[0x2d8 - 0x2cc];  // 0x2cc
	int m_unk0x2d8;                  // 0x2d8
	char m_unk0x2dc[4];              // 0x2dc
	float m_unk0x2e0;                // 0x2e0
	float m_unk0x2e4;                // 0x2e4
	char m_unk0x2e8[0x308 - 0x2e8];  // 0x2e8
	int m_unk0x308;                  // 0x308
	char m_unk0x30c[0x318 - 0x30c];  // 0x30c
	int m_unk0x318;                  // 0x318
	int m_unk0x31c;                  // 0x31c
	float m_unk0x320;                // 0x320
	char m_unk0x324[0x32c - 0x324];  // 0x324

	static int s_count; // 0x56f818
};

#endif // CARAI_H
