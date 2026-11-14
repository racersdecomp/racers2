#ifndef MINIFIG_H
#define MINIFIG_H

#include "modelinstance.h"
#include "objectlist.h"
#include "soundmanager.h"
#include "unk679e34.h"

// Character database (pointer at 0x554494; unit around 0x44db00). Provisional declaration.
class cUnk0x554494 {
public:
	int FUN_0044db00(const char* p_name, int* p_result);
	int FUN_0044dcf0(const char* p_name, int* p_result);
	int FUN_0044dec0(const char* p_name);
	int FUN_0044d8c0(int p_a, int p_b);
	int FUN_0044d920(int p_a);
	int FUN_0044d940(int p_a, int p_b);
	int FUN_0044da70(int p_a);
	void FUN_0044dfe0(int p_a, int p_b);
	void FUN_0044e060(int p_a, int p_b, int p_c);
	void FUN_0044e190(int p_a, int p_b, int p_c);
};

extern cUnk0x554494* g_unk0x554494;

// A name stored without running sName24's constructor (the original copies the bytes).
struct sNameData {
	char m_name[0x18];
};

inline const sNameData& FUN_inline_NameData(const sName24& p_name)
{
	return *(const sNameData*) &p_name;
}

// Description of a cMiniFig (constructor 0x44f450); laid out like sObjectDesc up to 0x34.
// SIZE 0x64
struct sMiniFigDesc {
	sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const sName24& p_name);

	union {
		unsigned int m_flags; // 0x00, 2 in the constructor
		struct {
			unsigned int m_unk0x00 : 5;
			unsigned int m_layer : 8; // bits 5-12, as in sObjectDesc::m_flags
			unsigned int m_unk0x01 : 19;
		};
	};
	sNameData m_name;           // 0x04
	sNameData m_parentName;     // 0x1c
	int m_unk0x34;              // 0x34
	int m_unk0x38;              // 0x38
	int m_unk0x3c;              // 0x3c
	int m_unk0x40;              // 0x40
	int m_unk0x44;              // 0x44
	int m_unk0x48;              // 0x48
	sNameData m_unk0x4c;        // 0x4c
};

// Animation controller of a character part (cMiniFigPart::m_unk0x1e4). Provisional; the methods
// are at 0x4c5560 - 0x4c5720.
class cUnk0x4c5560 {
public:
	int FUN_004c5560(const char* p_name, int p_slot);
	void FUN_004c55f0(const char* p_name, int p_slot);
	void FUN_004c5640(int p_id, int p_slot);
	void FUN_004c56a0(int p_slot, float p_a, float p_b, int p_c);
	void FUN_004c56c0(int p_slot, int p_a);
	void FUN_004c5720(float p_a);
};

// cObject::m_flags viewed on its own: bit 3 (0x08) is "visible"; 0x2000000 is set whenever it is
// cleared.
struct sMiniFigFlags {
	void FUN_inline_Changed()
	{
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	void FUN_inline_Show()
	{
		if ((m_flags & 8) != 8) {
			m_flags |= 8;
			FUN_inline_Changed();
		}
	}
	void FUN_inline_Hide()
	{
		if (m_flags & 8) {
			m_flags &= ~8;
			FUN_inline_Changed();
		}
	}

	unsigned int m_flags;
};

// One model of a character (body or head), vtable 0x531b90. Provisional: only the fields the
// cMiniFig methods touch are named. The sub-object at 0x58 is a cUnk0x54-style physical part.
// SIZE 0x3a0
class cMiniFigPart : public cObject {
public:
	cUnk0x54* FUN_inline_Body() { return (cUnk0x54*) ((char*) this + 0x58); }

	sMiniFigFlags* FUN_inline_Flags() { return (sMiniFigFlags*) &m_flags; }

	void FUN_004c1e10(int p_a);
	void FUN_004c2b60(sVec3* p_pos, sQuat* p_rot);

	char m_unk0x58[0x60 - 0x58];       // 0x58
	cUnk0x4d7eb0* m_unk0x60;           // 0x60
	char m_unk0x64[0x180 - 0x64];      // 0x64
	float m_unk0x180;                  // 0x180
	int m_unk0x184;                    // 0x184
	int m_unk0x188;                    // 0x188
	unsigned int m_unk0x18c;           // 0x18c
	char m_unk0x190[0x19c - 0x190];    // 0x190
	sVec3 m_unk0x19c;                  // 0x19c
	char m_unk0x1a8[0x1cc - 0x1a8];    // 0x1a8
	float m_unk0x1cc;                  // 0x1cc
	char m_unk0x1d0[0x1e4 - 0x1d0];    // 0x1d0
	cUnk0x4c5560* m_unk0x1e4;          // 0x1e4
	char m_unk0x1e8[0x304 - 0x1e8];    // 0x1e8
	cSoundVoice* m_unk0x304[4];        // 0x304
};

// Per-character table entry of the table g_unk0x53e3c0 points at (entries 0x344 bytes apart,
// starting at 0x360). Provisional.
struct sUnk0x53e3c0Entry {
	sVec3 m_unk0x00;      // 0x00 (0x360 in the table object)
	int m_unk0x0c;        // 0x0c
	int m_unk0x10;        // 0x10
	int m_unk0x14;        // 0x14
	char m_unk0x18[0x344 - 0x18];
};

class cUnk0x53e3c0 {
public:
	char m_unk0x00[0x0c];                 // 0x00
	int m_unk0x0c;                        // 0x0c
	char m_unk0x10[0x360 - 0x10];         // 0x10
	sUnk0x53e3c0Entry m_entries[1];       // 0x360
};

extern cUnk0x53e3c0* g_unk0x53e3c0;

// The vehicle a character stands next to or rides in. Provisional.
class cMiniFigCar : public cObject {
public:
	virtual int VTable0x50() { return 0; }          // 0x50
	virtual sVec3* VTable0x54() { return 0; }       // 0x54
	virtual sQuat* VTable0x58() { return 0; }       // 0x58

	void FUN_00449750(int p_a, int p_b, float p_c, float p_d);

	int m_unk0x58;                 // 0x58 index into g_unk0x53e3c0's table
};

// Members of cMiniFig with inline constructors (the original constructed them in the initialiser
// list: zero vector, identity rotation).
struct sMiniFigVec3 : public sVec3 {
	sMiniFigVec3()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
};

struct sMiniFigQuat : public sQuat {
	sMiniFigQuat()
	{
		sVec3 v = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		*(sVec3*) this = v;
		m_w = 1.0f;
	}
};

// LEGO character (unit around 0x44f450, vtable 0x531be4). Provisional declaration.
// SIZE 0x198
// VTABLE: LEGORACERS2 0x531be4
class cMiniFig : public cObject {
public:
	cMiniFig(sMiniFigDesc* p_desc); // 0x44f450
	~cMiniFig();                    // 0x44f560
	int VTable0x44(int p_a, int p_b); // vtable+0x44 (0x450e40)
	// FUNCTION: LEGORACERS2 0x44f530
	virtual int VTable0x50() { return sizeof(*this); } // vtable+0x50

	void FUN_0044f570(int p_a);
	void FUN_0044f5d0(int p_a, int p_b);
	void FUN_0044f610(int p_a);
	void FUN_0044f650(int p_a);
	void FUN_0044f690(int p_a);
	void FUN_0044f6e0(int p_state);
	void FUN_0044f7c0(const sVec3* p_pos);
	void FUN_0044f820(const sVec3* p_pos);
	void FUN_0044f920();
	void FUN_0044f960();
	void FUN_0044fec0();
	void FUN_004503e0();
	void FUN_00450500();
	void FUN_00450c30();
	void FUN_0044fe60(const sVec3* p_vec);
	void FUN_00450c10();
	void FUN_00451210();
	void FUN_00451250(const sUnk0x08* p_a);
	void FUN_00451270(int p_a);
	void FUN_00451280();
	void FUN_00451290();

	int m_state;                  // 0x58
	cMiniFigCar* m_unk0x5c;       // 0x5c
	char m_unk0x60[0x64 - 0x60];  // 0x60
	cMiniFigPart* m_unk0x64;      // 0x64
	cMiniFigPart* m_unk0x68;      // 0x68
	cModel* m_unk0x6c;            // 0x6c
	int m_unk0x70;                // 0x70
	int m_unk0x74;                // 0x74
	int m_unk0x78;                // 0x78
	int m_unk0x7c;                // 0x7c
	char m_unk0x80[0x90 - 0x80];  // 0x80
	int m_unk0x90;                // 0x90
	char m_unk0x94[0x98 - 0x94];  // 0x94
	int m_unk0x98;                // 0x98
	int m_unk0x9c;                // 0x9c
	int m_unk0xa0;                // 0xa0
	sNameData m_unk0xa4;          // 0xa4
	sMiniFigVec3 m_unk0xbc;      // 0xbc
	sMiniFigQuat m_unk0xc8;      // 0xc8
	int m_unk0xd8;                // 0xd8
	int m_unk0xdc;                // 0xdc
	char m_unk0xe0[0x108 - 0xe0]; // 0xe0
	float m_unk0x108;             // 0x108
	float m_unk0x10c;             // 0x10c
	char m_unk0x110[0x180 - 0x110]; // 0x110
	sUnk0x08 m_unk0x180;          // 0x180
	int m_unk0x188;               // 0x188
	char m_unk0x18c[0x198 - 0x18c]; // 0x18c
};

#endif // MINIFIG_H
