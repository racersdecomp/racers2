#ifndef MINIFIG_H
#define MINIFIG_H

#include "modelinstance.h"
#include "objectlist.h"
#include "factoryrefs.h"
#include "controller.h"
#include "foyerhotspot.h"
#include "random.h"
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
struct sUnk0x4c5560Inner {
	char m_unk0x00[0x144]; // 0x00
	float m_unk0x144;      // 0x144
};

struct sUnk0x4c5560Slot {
	int m_unk0x00;                // 0x00
	sUnk0x4c5560Inner* m_unk0x04; // 0x04
};

class cUnk0x4c5560 {
public:
	int FUN_004c5560(const char* p_name, int p_slot);
	void FUN_004c55f0(const char* p_name, int p_slot);
	void FUN_004c5640(int p_id, int p_slot);
	void FUN_004c56a0(int p_slot, float p_a, float p_b, int p_c);
	void FUN_004c56c0(int p_slot, float p_a);
	void FUN_004c5720(float p_a);

	char m_unk0x00[0x84];         // 0x00
	int m_unk0x84;                // 0x84
	char m_unk0x88[0x90 - 0x88];  // 0x88
	sUnk0x4c5560Slot* m_unk0x90[4]; // 0x90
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

	void FUN_inline_SetBit2()
	{
		if ((m_flags & 2) != 2) {
			m_flags |= 2;
		}
	}

	unsigned int m_flags;
};

class cMiniFig;

// One model of a character (body or head), vtable 0x531b90. Provisional: only the fields the
// cMiniFig methods touch are named. The sub-object at 0x58 is a cUnk0x54-style physical part.
// SIZE 0x3a0
class cMiniFigPart : public cObject {
public:
	cUnk0x54* FUN_inline_Body() { return (cUnk0x54*) ((char*) this + 0x58); }

	sMiniFigFlags* FUN_inline_Flags() { return (sMiniFigFlags*) &m_flags; }

	void FUN_00451800(float p_speed);
	void FUN_00451960(const sName24* p_name, int* p_value);
	void FUN_004518d0();
	void FUN_00452fc0();
	void FUN_004c1e10(int p_a);
	void FUN_004525b0(float p_a, int p_b);
	void FUN_004c26e0(int p_a);
	void FUN_004c24b0(const sVec3* p_a);
	void FUN_00452a40(const sQuat* p_a);
	void FUN_004c2b60(sVec3* p_pos, sQuat* p_rot);

	char m_unk0x58[0x60 - 0x58];       // 0x58
	cUnk0x4d7eb0* m_unk0x60;           // 0x60
	char m_unk0x64[0xf4 - 0x64];       // 0x64
	int m_unk0xf4;                     // 0xf4
	char m_unk0xf8[0x100 - 0xf8];      // 0xf8
	sVec3 m_unk0x100;                  // 0x100
	char m_unk0x10c[0x118 - 0x10c];    // 0x10c
	sVec3 m_unk0x118;                  // 0x118
	char m_unk0x124[0x180 - 0x124];    // 0x124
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
	char m_unk0x1e8[0x2b8 - 0x1e8];    // 0x1e8
	sVec3 m_unk0x2b8;                  // 0x2b8
	char m_unk0x2c4[0x300 - 0x2c4];    // 0x2c4
	int m_unk0x300;                    // 0x300
	cSoundVoice* m_unk0x304[4];        // 0x304
	char m_unk0x314[0x39c - 0x314];    // 0x314
	cMiniFig* m_unk0x39c;              // 0x39c
};

// Tracked point the characters walk to (g_unk0x554470->m_unk0x6c). Provisional.
class cUnk0x46a100 {
public:
	void FUN_0046a100(sVec3* p_out);
};

class cUnk0x554470 {
public:
	char m_unk0x00[0x6c];     // 0x00
	cUnk0x46a100* m_unk0x6c;  // 0x6c
};

extern cUnk0x554470* g_unk0x554470;
extern int g_unk0x572f94;
extern int g_unk0x554450;
extern char g_unk0x576f50[];
extern char g_unk0x576fb0[];
extern char g_unk0x577030[];
extern char g_unk0x577060[];
extern char g_unk0x577078[];

class cUnk0x5544b4 {
public:
	char m_unk0x00[0xf8]; // 0x00
	int m_unk0xf8;        // 0xf8
};

extern cUnk0x5544b4* g_unk0x5544b4;

// Provisional: the tracks table g_unk0x554474 points at (checkpoint positions per index).
struct sUnk0x554474Entry {
	char m_unk0x00[0x168]; // 0x00
	sVec3 m_unk0x168;      // 0x168
};

struct sUnk0x554474Inner {
	char m_unk0x00[0x68];             // 0x00
	sUnk0x554474Entry* m_unk0x68[8];  // 0x68
	char m_unk0x88[0x134 - 0x88];     // 0x88
	int m_unk0x134;                   // 0x134
};

class cUnk0x554474 {
public:
	char m_unk0x00[0x64];       // 0x00
	sUnk0x554474Inner* m_unk0x64; // 0x64
};

extern cUnk0x554474* g_unk0x554474;
extern float g_unk0x579128;

// Per-character table entry of the table g_unk0x53e3c0 points at (entries 0x344 bytes apart,
// starting at 0x360). Provisional.
struct sUnk0x53e3c0Entry {
	sVec3 m_unk0x00;      // 0x00 (0x360 in the table object)
	int m_unk0x0c;        // 0x0c
	int m_unk0x10;        // 0x10
	int m_unk0x14;        // 0x14
	int m_unk0x18;        // 0x18
	int m_unk0x1c;        // 0x1c
	char m_unk0x20[0x344 - 0x20];
};

class cUnk0x53e3c0 {
public:
	char m_unk0x00[0x0c];                 // 0x00
	int m_unk0x0c;                        // 0x0c
	char m_unk0x10[0x360 - 0x10];         // 0x10
	sUnk0x53e3c0Entry m_entries[1];       // 0x360
};

extern cUnk0x53e3c0* g_unk0x53e3c0;

// Provisional: object the car links to (m_unk0x14 is an index into g_unk0x554474's table).
struct sCarLink {
	char m_unk0x00[0x14]; // 0x00
	int m_unk0x14;        // 0x14
};

// Provisional: the car's physics state, only the velocity.
struct sCarPhysics {
	char m_unk0x00[0x118];  // 0x00
	sVec3 m_unk0x118;       // 0x118
};

// Force feedback device of a controller. Provisional.
class cMiniFigDevice {
public:
	virtual int VTable0x00(int p_a);
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual int VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c(float p_a);
	virtual void VTable0x30(int p_a);
	virtual void VTable0x34();
	virtual void VTable0x38(float p_a, float p_b);
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
};

// The vehicle a character stands next to or rides in. Provisional.
class cMiniFigCar : public cObject {
public:
	virtual int VTable0x50() { return 0; }          // 0x50
	virtual sVec3* VTable0x54() { return 0; }       // 0x54
	virtual sQuat* VTable0x58() { return 0; }       // 0x58
	virtual void VTable0x5c() {}                    // 0x5c
	virtual void VTable0x60() {}                    // 0x60
	virtual void VTable0x64() {}                    // 0x64
	virtual void VTable0x68(int p_a) {}             // 0x68

	void FUN_00449750(int p_a, int p_b, float p_c, float p_d);

	int m_unk0x58;                 // 0x58 index into g_unk0x53e3c0's table
	char m_unk0x5c[0x60 - 0x5c];   // 0x5c
	int m_unk0x60;                 // 0x60
	char m_unk0x64[0x68 - 0x64];   // 0x64
	int m_unk0x68;                 // 0x68
	char m_unk0x6c[0x70 - 0x6c];   // 0x6c
	float m_unk0x70;               // 0x70
	char m_unk0x74[0x80 - 0x74];   // 0x74
	int m_unk0x80;                 // 0x80
	int m_unk0x84;                 // 0x84
	char m_unk0x88[0xdc - 0x88];   // 0x88
	int m_unk0xdc;                 // 0xdc
	char m_unk0xe0[0xe4 - 0xe0];   // 0xe0
	float m_unk0xe4;               // 0xe4
	float m_unk0xe8;               // 0xe8
	char m_unk0xec[0xf4 - 0xec];   // 0xec
	short m_unk0xf4;               // 0xf4
	char m_unk0xf6[0x120 - 0xf6];  // 0xf6
	sCarLink* m_unk0x120;          // 0x120
	char m_unk0x124[0x194 - 0x124]; // 0x124
	float m_unk0x194;              // 0x194
	char m_unk0x198[0x1e8 - 0x198]; // 0x198
	sCarPhysics* m_unk0x1e8;       // 0x1e8
	int m_unk0x1ec;                // 0x1ec
	cMiniFigDevice* m_unk0x1f0;    // 0x1f0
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
	int VTable0x18(float p_time);   // vtable+0x18 (0x44f250)
	void FUN_004a2fe0();            // vtable+0x1c (0x44f0d0)
	int VTable0x44(int p_a, int p_b); // vtable+0x44 (0x450e40)
	// FUNCTION: LEGORACERS2 0x44f530
	virtual int VTable0x50() { return sizeof(*this); } // vtable+0x50

	void FUN_0044f570(int p_a);
	void FUN_0044f5d0(int p_a, int p_b);
	void FUN_0044f610(int p_a);
	void FUN_0044f650(int p_a);
	void FUN_0044f690(int p_a);
	void FUN_00450300(const char* p_name, float p_a, int p_b);
	void FUN_0044f6e0(int p_state);
	void FUN_0044f7c0(const sVec3* p_pos);
	void FUN_0044f820(const sVec3* p_pos);
	void FUN_0044f920();
	void FUN_0044f960();
	void FUN_0044fac0(float p_time);
	void FUN_00450070(float p_time);
	void FUN_00450720(float p_time);
	void FUN_0044fec0();
	void FUN_004503e0();
	void FUN_00450500();
	void FUN_00450c30();
	void FUN_0044fe60(const sVec3* p_vec);
	void FUN_00450c10();
	void FUN_00450d10(float p_time);
	void FUN_00450d60();
	void FUN_00451440();
	void FUN_004504a0(float p_time);
	void FUN_004513f0();
	void FUN_00451540(float p_a);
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
	int m_unk0x80;                // 0x80
	char m_unk0x84[0x90 - 0x84];  // 0x84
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
	int m_unk0xe0;                // 0xe0
	float m_unk0xe4;              // 0xe4
	float m_unk0xe8;              // 0xe8
	int m_unk0xec;                // 0xec
	int m_unk0xf0;                // 0xf0
	int m_unk0xf4;                // 0xf4
	int m_unk0xf8;                // 0xf8
	int m_unk0xfc;                // 0xfc
	int m_unk0x100;               // 0x100
	int m_unk0x104;               // 0x104
	float m_unk0x108;             // 0x108
	float m_unk0x10c;             // 0x10c
	int m_unk0x110;               // 0x110
	int m_unk0x114;               // 0x114
	int m_unk0x118;               // 0x118
	int m_unk0x11c;               // 0x11c
	int m_unk0x120;               // 0x120
	char m_unk0x124[0x128 - 0x124]; // 0x124
	int m_unk0x128;               // 0x128
	char m_unk0x12c[0x138 - 0x12c]; // 0x12c
	float m_unk0x138;             // 0x138
	float m_unk0x13c;             // 0x13c
	const char* m_unk0x140;       // 0x140
	int m_unk0x144;               // 0x144
	int m_unk0x148;               // 0x148
	int m_unk0x14c;               // 0x14c
	int m_unk0x150;               // 0x150
	float m_unk0x154;             // 0x154
	char m_unk0x158[0x164 - 0x158]; // 0x158
	int m_unk0x164;               // 0x164
	float m_unk0x168;             // 0x168
	int m_unk0x16c;               // 0x16c
	float m_unk0x170;             // 0x170
	float m_unk0x174;             // 0x174
	int m_unk0x178;               // 0x178
	int m_unk0x17c;               // 0x17c
	sUnk0x08 m_unk0x180;          // 0x180
	int m_unk0x188;               // 0x188
	char m_unk0x18c[0x198 - 0x18c]; // 0x18c
};

#endif // MINIFIG_H
