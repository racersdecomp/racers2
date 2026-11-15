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
#include "generalmobile.h"
#include "animmaster.h"
#include "skeleton.h"
#include "aisupervisor.h"
#include "bonussupport.h"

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
	const sFileName* FUN_0044d870(int p_a, int p_b);
	void FUN_0044dfe0(int p_a, int p_b);
	void FUN_0044e060(int p_a, int p_b, int p_c);
	void FUN_0044e190(int p_a, int p_b, int p_c);

	char m_unk0x00[0x458]; // 0x00
	int m_unk0x458;        // 0x458 (unk463b60.cpp: the character builder reads 0x458 - 0x470)
	int m_unk0x45c;        // 0x45c
	int m_unk0x460;        // 0x460
	int m_unk0x464;        // 0x464
	int m_unk0x468;        // 0x468
	int m_unk0x46c;        // 0x46c
	int m_unk0x470;        // 0x470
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
// SIZE 0x68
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
	int m_unk0x64;              // 0x64 (globals of this type are 0x68 apart, sharedchars.cpp)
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

// It is a cAnimMaster (animmaster.h): the methods forward to it.
class cUnk0x4c5560 {
public:
	cAnimMaster* FUN_inline_Master() { return (cAnimMaster*) this; }
	int FUN_004c5560(const char* p_name, int p_slot) { return FUN_inline_Master()->FUN_004c5560(p_name, p_slot); }
	void FUN_004c55f0(const char* p_name, int p_slot) { FUN_inline_Master()->FUN_004c55f0(p_name, p_slot); }
	void FUN_004c5640(int p_id, int p_slot) { FUN_inline_Master()->FUN_004c5640(p_id, p_slot); }
	void FUN_004c56a0(int p_slot, float p_a, float p_b, int p_c) { FUN_inline_Master()->FUN_004c56a0(p_slot, p_a, p_b, p_c); }
	void FUN_004c56c0(int p_slot, float p_a) { FUN_inline_Master()->FUN_004c56c0(p_slot, p_a); }
	void FUN_004c5720(float p_a) { FUN_inline_Master()->FUN_004c5720(p_a); }
	void FUN_004c5680(int p_slot) { FUN_inline_Master()->FUN_004c5680(p_slot); }
	void FUN_004c56e0(float p_a, int p_slot) { FUN_inline_Master()->FUN_004c56e0(p_a, p_slot); }
	float FUN_004c5700(int p_slot) { return FUN_inline_Master()->FUN_004c5700(p_slot); }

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

	// Layer bits of a character part: clear 0x1f2000, set 0xc000 (body) / clear 0x1fc000, set 0x2000 (head).
	void FUN_inline_SetBody()
	{
		m_flags = m_flags & 0xffe0dfff | 0xc000;
	}
	void FUN_inline_SetHead()
	{
		m_flags = m_flags & 0xffe03fff | 0x2000;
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
class cMiniFigCar;

// Description of the shield effect of a character (passed to the renderer's FUN_004c0770).
// SIZE 0x58
struct sMiniFigShieldDesc {
	sMiniFigShieldDesc()
	{
		for (int i = 0; i < 0x16; i++) {
			m_data[i] = 0;
		}

		((float*) m_data)[0x0c] = 1.0f;
		((float*) m_data)[0x0d] = 1.0f;
		((float*) m_data)[0x0e] = 1.0f;
		((float*) m_data)[0x0f] = 1.0f;
		((float*) m_data)[0x11] = 0.5f;
		m_data[0x12] = 1;
	}

	void FUN_004c04e0(const char* p_name) { ((sAIShieldName*) this)->FUN_004c04e0(p_name); } // sets the name (0x00 - 0x18; aisupervisor.h)

	int m_data[0x16];
};

// Contact record handed to the body's collision slot (0x451640). Provisional.
struct sMiniFigContact {
	sVec3 m_unk0x00;               // 0x00
	sVec3 m_unk0x0c;               // 0x0c
	char m_unk0x18[0x28 - 0x18];   // 0x18
	cMobileBody* m_unk0x28;        // 0x28
	cMobileBody* m_unk0x2c;        // 0x2c
	sVec3 m_unk0x30;               // 0x30
};

// What the body's slot 3 (0x0c) takes as its first argument.
struct sMiniFigImpulse {
	float m_unk0x00;               // 0x00
	int m_unk0x04;                 // 0x04
	int m_unk0x08;                 // 0x08
	unsigned char m_colour[4];     // 0x0c
	short m_unk0x10;               // 0x10
	struct {
		unsigned short m_bit0 : 1;
		unsigned short m_bit1 : 1;
	} m_flags;                     // 0x12
};

// 12-byte value built by 0x4403d0 (the first three bytes reversed).
struct sMiniFigColour {
	sMiniFigColour(const unsigned char* p_bytes)
	{
		m_bytes[2] = p_bytes[0];
		m_bytes[1] = p_bytes[1];
		m_bytes[0] = p_bytes[2];
		m_bytes[3] = p_bytes[3];
	}

	unsigned char m_bytes[4];
	int m_unk0x04;
	int m_unk0x08;
};

// Length of a vector (0x4403a0; same as sVec3 in 0x4af2b0, a separate copy).
class cUnk0x4403a0 {
public:
	float FUN_004403a0();
};

// Effect trigger at the pointer 0x5430f8 (unit around 0x4403f0). Provisional.
class cUnk0x5430f8 {
public:
	void FUN_004403f0(const sMiniFigColour* p_colour, float p_strength);
};

extern cUnk0x5430f8* g_unk0x5430f8;

// What g_unk0x55449c->m_unk0x88 points at (0x4766c0: spawn a spray at a position). Provisional.
class cUnk0x4766c0 {
public:
	void FUN_004766c0(sVec3* p_pos, sVec3* p_dir, cUnk0x54* p_owner, int p_flag);
};

struct sUnk0x55449cView {
	char m_unk0x00[0x88];       // 0x00
	cUnk0x4766c0* m_unk0x88;    // 0x88
};

// Description of the body of a character (model, skeleton and animation files): sGeneralMobileDesc
// plus two file names (0xf0: "bsb", 0x170: "skn"; the model is the "md2" in sGeneralMobileDesc).
// SIZE 0x1f0
struct sMiniFigBodyDesc : public sGeneralMobileDesc {
	sMiniFigBodyDesc(const char* p_skn, const char* p_bsb, const char* p_md2);

	sFileName m_bsb; // 0xf0
	sFileName m_skn; // 0x170
};

// Description of the head of a character (SIZE 0xf0).
struct sMiniFigHeadDesc : public sGeneralMobileDesc {
	sMiniFigHeadDesc(const char* p_md2);
};

// Stand-in for cSkelMobile (0x452460, unit 0x452360, size 0x39c) and its bases: its constructor
// is out of line and not decompiled in this tree. cSkelMobile is cluster ci-ui's (g22): at the final
// merge derive cMiniFigPart from it and drop this class and its 0x452460 stub (stubs_game.cpp).
// cMiniFigPart declares the members from 0x18c on, so the allocated size (0x3a0) is right.
class cMiniFigBase : public cUnk0x5308d0 {
public:
	cMiniFigBase(sGeneralMobileDesc* p_desc); // 0x452460
};

// One model of a character (body, with an animated skeleton), size 0x3a0. Like cGeneralMobile it
// has two vtables: 0x531b90 at +0 (cObject) and 0x531b40 at +0x58 (cMobileBody). The head is a
// plain cUnk0x5308d0, which cMiniFig also types as cMiniFigPart (provisional).
// VTABLE: LEGORACERS2 0x531b90 cObject
// VTABLE: LEGORACERS2 0x531b40 cMobileBody
class cMiniFigPart : public cMiniFigBase {
public:
	cMiniFigPart(sGeneralMobileDesc* p_desc); // 0x44ec20

	cUnk0x54* FUN_inline_Body() { return (cUnk0x54*) ((char*) this + 0x58); }

	sMiniFigFlags* FUN_inline_Flags() { return (sMiniFigFlags*) &m_flags; }

	virtual int VTable0x20();                         // 0x4518d0 (and 0x451a80, the thunk for the body's slot)
	virtual void VTable0x3c(const sName24* p_name, void* p_value); // 0x451960 (cObject slot 15)
	virtual int VTable0x50() { return sizeof(*this); } // 0x445ee0

	// Body slot 4 (0x451640): compiled with this = the body, like the original.
	virtual void VTable0x10(int p_contact);

	void FUN_00451800(float p_speed);
	int FUN_00452fc0();
	// cSkeleton's (skeleton.h), sCamOwner's (camerarig.h) and cBonusPerson's (bonussupport.h) methods.
	void FUN_004c1e10(int p_a) { ((cSkeleton*) this)->FUN_004c1e10(p_a); }
	void FUN_004525b0(float p_a, int p_b);
	void FUN_004c26e0(int p_a); // (sCamOwner's stub, camerarig.h; inline in minifig.cpp)
	void FUN_004c24b0(const sVec3* p_a) { ((cSkeleton*) this)->FUN_004c24b0(p_a); }
	void FUN_00452a40(const sQuat* p_a) { ((cBonusPerson*) this)->FUN_00452a40((sQuat*) p_a); }
	void FUN_004c2b60(sVec3* p_pos, sQuat* p_rot);
	void FUN_004c2770(float p_angle) { ((cSkeleton*) this)->FUN_004c2770(p_angle); }
	void FUN_004524c0(cMiniFigCar* p_car, int p_a);
	void FUN_00452a80(float p_a);
	void FUN_00453210(int p_a);

	unsigned int m_unk0x18c;           // 0x18c
	char m_unk0x190[0x19c - 0x190];    // 0x190
	sVec3 m_unk0x19c;                  // 0x19c
	char m_unk0x1a8[0x1cc - 0x1a8];    // 0x1a8
	float m_unk0x1cc;                  // 0x1cc
	char m_unk0x1d0[0x1e4 - 0x1d0];    // 0x1d0
	cUnk0x4c5560* m_unk0x1e4;          // 0x1e4
	char m_unk0x1e8[0x2a8 - 0x1e8];    // 0x1e8
	unsigned int m_unk0x2a8;           // 0x2a8
	char m_unk0x2ac[0x2b8 - 0x2ac];    // 0x2ac
	sVec3 m_unk0x2b8;                  // 0x2b8
	char m_unk0x2c4[0x300 - 0x2c4];    // 0x2c4
	int m_unk0x300;                    // 0x300
	union {
		struct {
			int m_unk0x304;            // 0x304
			int m_unk0x308;            // 0x308
			cSoundVoice* m_unk0x30c;   // 0x30c
			cSoundVoice* m_unk0x310;   // 0x310
		};
		cSoundVoice* m_unk0x304v[4];   // 0x304 (the footstep voices are the last two)
	};
	char m_unk0x314[0x338 - 0x314];    // 0x314
	int m_unk0x338;                    // 0x338
	float m_unk0x33c;                  // 0x33c
	int m_unk0x340;                    // 0x340
	int m_unk0x344;                    // 0x344
	float m_unk0x348;                  // 0x348
	int m_unk0x34c;                    // 0x34c
	int m_unk0x350;                    // 0x350
	char m_unk0x354[0x39c - 0x354];    // 0x354
	cMiniFig* m_unk0x39c;              // 0x39c
};

// Tracked point the characters walk to (g_unk0x554470->m_unk0x6c). Provisional.
class cUnk0x46a100 {
public:
	void FUN_0046a100(sVec3* p_out);
};

// The objects at 0x554470 (unk554470.h cUnk0x554470), 0x5544b4 (bonusgame.h cBonusGame), 0x554474
// (startlights.h sUnk0x554474) and 0x53e3c0 (terrain.h sGameState) seen from the character code.
class cMiniFigWorld {
public:
	char m_unk0x00[0x6c];     // 0x00
	cUnk0x46a100* m_unk0x6c;  // 0x6c
};
inline cMiniFigWorld* FUN_inline_MiniFigWorld() { return (cMiniFigWorld*) g_unk0x554470; }

extern int g_unk0x572f94;
extern int g_unk0x554450;

class cMiniFigGame {
public:
	char m_unk0x00[0xf8]; // 0x00
	int m_unk0xf8;        // 0xf8
};
inline cMiniFigGame* FUN_inline_MiniFigGame() { return (cMiniFigGame*) g_unk0x5544b4; }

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

class cMiniFigTracks {
public:
	char m_unk0x00[0x64];       // 0x00
	sUnk0x554474Inner* m_unk0x64; // 0x64
};
inline cMiniFigTracks* FUN_inline_MiniFigTracks() { return (cMiniFigTracks*) g_unk0x554474; }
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

class cMiniFigTable {
public:
	char m_unk0x00[0x0c];                 // 0x00
	int m_unk0x0c;                        // 0x0c
	char m_unk0x10[0x360 - 0x10];         // 0x10
	sUnk0x53e3c0Entry m_entries[1];       // 0x360
};
inline cMiniFigTable* FUN_inline_MiniFigTable() { return (cMiniFigTable*) g_unk0x53e3c0; }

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

	// The driver is a cAIObject (aisupervisor.h).
	void FUN_00449750(int p_a, int p_b, float p_c, float p_d)
	{
		((cAIObject*) this)->FUN_00449750((cCamera*) p_a, (int*) p_b, p_c, p_d);
	}
	unsigned int* FUN_0044a4f0(int p_a) { return (unsigned int*) ((cAIObject*) this)->FUN_0044a4f0(p_a); }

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
	sMiniFigVec3& operator=(const sVec3& p_v)
	{
		*(sVec3*) this = p_v;
		return *this;
	}
};

struct sMiniFigQuat : public sQuat {
	sMiniFigQuat()
	{
		sVec3 v = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		*(sVec3*) this = v;
		m_w = 1.0f;
	}
	sMiniFigQuat& operator=(const sQuat& p_q)
	{
		*(sQuat*) this = p_q;
		return *this;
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
	void FUN_004a2f10();            // vtable+0x10 (0x44ec50)
	void FUN_004a2fe0();            // vtable+0x1c (0x44f0d0)
	void FUN_00450e70();
	void FUN_004512a0();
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
	int m_unk0x60;                // 0x60
	cMiniFigPart* m_unk0x64;      // 0x64
	cMiniFigPart* m_unk0x68;      // 0x68
	cModel* m_unk0x6c;            // 0x6c
	int m_unk0x70;                // 0x70
	int m_unk0x74;                // 0x74
	int m_unk0x78;                // 0x78
	int m_unk0x7c;                // 0x7c
	int m_unk0x80;                // 0x80
	int m_unk0x84;                // 0x84
	int m_unk0x88;                // 0x88
	int m_unk0x8c;                // 0x8c
	int m_unk0x90;                // 0x90
	int m_unk0x94;                // 0x94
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
	float m_unk0x120;             // 0x120
	float m_unk0x124;             // 0x124
	float m_unk0x128;             // 0x128
	float m_unk0x12c;             // 0x12c
	char m_unk0x130[0x138 - 0x130]; // 0x130
	float m_unk0x138;             // 0x138
	float m_unk0x13c;             // 0x13c
	const char* m_unk0x140;       // 0x140
	int m_unk0x144;               // 0x144
	int m_unk0x148;               // 0x148
	int m_unk0x14c;               // 0x14c
	float m_unk0x150;             // 0x150
	float m_unk0x154;             // 0x154
	char m_unk0x158[0x164 - 0x158]; // 0x158
	float m_unk0x164;             // 0x164
	float m_unk0x168;             // 0x168
	int m_unk0x16c;               // 0x16c
	float m_unk0x170;             // 0x170
	float m_unk0x174;             // 0x174
	int m_unk0x178;               // 0x178
	int m_unk0x17c;               // 0x17c
	sUnk0x08 m_unk0x180;          // 0x180
	int m_unk0x188;               // 0x188
	sVec3 m_unk0x18c;             // 0x18c
};

#endif // MINIFIG_H
