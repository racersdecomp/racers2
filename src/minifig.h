#ifndef MINIFIG_H
#define MINIFIG_H

#include "gmglobals.h"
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
#include "skelmobile.h"
#include "aisupervisor.h"
#include "bonussupport.h"
#include "chardb.h"

// Character database (g_unk0x554494, a cGameManager member, gmglobals.h): chardb.h.

// A name stored without running String24's constructor (the original copies the bytes).
struct sNameData {
	char m_name[0x18];
};

inline const sNameData& FUN_inline_NameData(const String24& p_name)
{
	return *(const sNameData*) &p_name;
}

// Description of a cLegoMiniFig (constructor 0x44f450); laid out like sObjectDesc up to 0x34.
// SIZE 0x64 (0x4297d0 frame: the description ends where the next stack object starts; the .bss copies are
// 8-byte aligned, 0x68 apart; an original variable sits at 0x56cc94 = g_unk0x56cc30 + 0x64)
struct sMiniFigDesc {
	sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const String24& p_name);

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

class cLegoMiniFig;
class cMiniFigCar;

// Description of the shield effect of a character (passed to the renderer's LoadMaterial).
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
	Vector m_unk0x00;               // 0x00
	Vector m_unk0x0c;               // 0x0c
	char m_unk0x18[0x28 - 0x18];   // 0x18
	cMobilePhysics* m_unk0x28;        // 0x28
	cMobilePhysics* m_unk0x2c;        // 0x2c
	Vector m_unk0x30;               // 0x30
};

// What the body's slot 3 (0x0c) takes as its first argument.
struct sMiniFigImpulse {
	float m_unk0x00;               // 0x00
	float m_unk0x04;               // 0x04 (float: the zero is stored as an immediate)
	float m_unk0x08;               // 0x08 amount, passed on as a float
	unsigned char m_colour[4];     // 0x0c
	short m_unk0x10;               // 0x10
	struct {
		unsigned short m_bit0 : 1;
		unsigned short m_bit1 : 1;
		unsigned short m_unk2 : 14; // cleared too (and ax, 3)
	} m_flags;                     // 0x12

	// The contact handlers (0x451640, 0x4402b0) update the flag word field by field (load / and / or / and / store
	// on the uninitialised word): a member setter keeps that chain, direct stores on the local fold to one constant.
	void FUN_inline_SetFlags(int p_bit0, int p_bit1, int p_rest)
	{
		m_flags.m_bit0 = p_bit0;
		m_flags.m_bit1 = p_bit1;
		m_flags.m_unk2 = p_rest;
	}
};

// 4-byte by-value argument of 0x4403f0: the colour bytes (built by 0x4403d0, the first three bytes
// reversed). The callers build it in place in the argument slot (push the scale, reserve a dword,
// mov ecx, esp, call 0x4403d0), so the scale is a separate float argument, not a member.
struct sMiniFigColour {
	sMiniFigColour(const unsigned char* p_bytes); // 0x4403d0 (legobrick.cpp)
	// match-only: a user copy constructor makes VC6 build the by-value argument in place (as the
	// original does) instead of in a local that is then copied (0x44c630, 0x4402b0, 0x451640)
	sMiniFigColour(const sMiniFigColour& p_other) { *(int*) m_bytes = *(const int*) p_other.m_bytes; }

	unsigned char m_bytes[4];
};

// Length of a vector (0x4403a0; the same bytes as Vector::FUN_004af2b0, but in-class: the original keeps the
// two apart, and its copy sits right after the first user cLegoCarBrick::VTable0x10, called from legowheel and
// minifig units too: an inline (pick-any) COMDAT kept from legobrick, the first object that emits it).
class cUnk0x4403a0 {
public:
	// FUNCTION: LEGORACERS2 0x4403a0
	float FUN_004403a0()
	{
		Vector* v = (Vector*) this;
		return sqrtf(v->m_x * v->m_x + v->m_y * v->m_y + v->m_z * v->m_z);
	}
};

// Effect trigger at the pointer 0x5430f8 (unit around 0x4403f0). Provisional.
class cUnk0x5430f8 {
public:
	void FUN_004403f0(const Vector* p_pos, float p_strength, sMiniFigColour p_colour, float p_scale); // 0x4403f0 (legobrick.cpp): a spark
};

extern cUnk0x5430f8* g_unk0x5430f8;

// What g_unk0x55449c->m_unk0x88 points at (0x4766c0: spawn a spray at a position). Provisional.
class cEffectFlameTrails;
typedef cEffectFlameTrails cUnk0x4766c0; // rageflame.h

struct sUnk0x55449cView {
	char m_unk0x00[0x88];       // 0x00
	cUnk0x4766c0* m_unk0x88;    // 0x88
};

// Description of the body of a character (model, skeleton and animation files): a cSkeleton
// description (sSkeletonDesc, skeleton.h: its 0x80 bytes at 0xf0 are the "bsb" skeleton file name)
// plus the "skn" name at 0x170; the model is the "md2" in sGeneralMobileDesc.
// SIZE 0x1f0
struct sMiniFigBodyDesc : public sSkeletonDesc {
	// The "bsb" name starts at 0xf0, inside sGeneralMobileDesc's m_unk0xf0 - m_unk0xfc (the original's
	// description of a general mobile is 0xf0 bytes long).
	sFileName& FUN_inline_Bsb() { return *(sFileName*) &m_unk0xf0; } // 0xf0
	char m_unk0x100[0x170 - 0x100];                                   // the rest of the bsb name
	sFileName m_skn;                                                   // 0x170
};

// Description of the head of a character (SIZE 0xf0).
struct sMiniFigHeadDesc : public sGeneralMobileDesc {
};

// One model of a character (body, with an animated skeleton): a cWalkerSkeleton (skelmobile.h) plus
// the character that owns it, 0x3a0 bytes. The head is a plain cUnk0x5308d0, which cLegoMiniFig also
// types as cLegoSkeleton (provisional).
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531b90 cObject
// VTABLE: LEGORACERS2 0x531b40 cMobilePhysics
class cLegoSkeleton : public cWalkerSkeleton {
public:
	cLegoSkeleton(sSkeletonDesc* p_desc); // 0x44ec20

	cUnk0x54* FUN_inline_Body() { return (cUnk0x54*) ((char*) this + 0x58); }

	sMiniFigFlags* FUN_inline_Flags() { return (sMiniFigFlags*) &m_flags; }

	virtual int VTable0x20();                         // 0x4518d0 (and 0x451a80, the thunk for the body's slot)
	virtual void ProcessMessage(const String24* p_name, void* p_value); // 0x451960 (cObject slot 15)
	// FUNCTION: LEGORACERS2 0x445ee0 FOLDED
	virtual int VTable0x50() { return sizeof(*this); } // 0x445ee0

	// Body slot 4 (0x451640): compiled with this = the body, like the original.
	virtual void CollisionEffectCallBack(int p_contact);

	void FUN_00451800(float p_speed);

	cLegoMiniFig* m_unk0x39c;              // 0x39c
};

// Tracked point the characters walk to (g_unk0x554470->m_unk0x6c). Provisional.
class cUnk0x46a100 {
public:
	void GetDriverPos(Vector* p_out);
};

// The objects at 0x554470 (unk554470.h cUnk0x554470), 0x5544b4 (bonusgame.h cBonusGameManager), 0x554474
// (startlights.h cRaceManager) and 0x53e3c0 (terrain.h sGameState) seen from the character code.
class cMiniFigWorld {
public:
	char m_unk0x00[0x6c];     // 0x00
	cUnk0x46a100* m_unk0x6c;  // 0x6c
};
inline cMiniFigWorld* FUN_inline_MiniFigWorld() { return (cMiniFigWorld*) g_unk0x554470; }

extern int g_unk0x572f94;

class cMiniFigGame {
public:
	char m_unk0x00[0xf8]; // 0x00
	int m_unk0xf8;        // 0xf8
};
inline cMiniFigGame* FUN_inline_MiniFigGame() { return (cMiniFigGame*) g_unk0x5544b4; }

// Provisional: the tracks table g_unk0x554474 points at (checkpoint positions per index).
struct sUnk0x554474Entry {
	char m_unk0x00[0x168]; // 0x00
	Vector m_unk0x168;      // 0x168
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

// Per-character table entry of the table gpRaceData points at (entries 0x344 bytes apart,
// starting at 0x360). Provisional.
struct sUnk0x53e3c0Entry {
	Vector m_unk0x00;      // 0x00 (0x360 in the table object)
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
inline cMiniFigTable* FUN_inline_MiniFigTable() { return (cMiniFigTable*) gpRaceData; }

// Provisional: object the car links to (m_unk0x14 is an index into g_unk0x554474's table).
struct sCarLink {
	char m_unk0x00[0x14]; // 0x00
	int m_unk0x14;        // 0x14
};

// Provisional: the car's physics state, only the velocity.
struct sCarPhysics {
	char m_unk0x00[0x118];  // 0x00
	Vector m_unk0x118;       // 0x118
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
	virtual Vector* VTable0x54() { return 0; }       // 0x54
	virtual Quaternion* VTable0x58() { return 0; }       // 0x58
	virtual void VTable0x5c() {}                    // 0x5c
	virtual void VTable0x60() {}                    // 0x60
	virtual void VTable0x64() {}                    // 0x64
	virtual void VTable0x68(int p_a) {}             // 0x68

	// The driver is a cLegoRacer (aisupervisor.h).
	void ProcessNormalRacerCamera(int p_a, int p_b, float p_c, float p_d)
	{
		((cLegoRacer*) this)->ProcessNormalRacerCamera((cCamera*) p_a, (int*) p_b, p_c, p_d);
	}
	unsigned int* GetControlData(int p_a) { return (unsigned int*) ((cLegoRacer*) this)->GetControlData(p_a); }

	int m_unk0x58;                 // 0x58 index into gpRaceData's table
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

// Members of cLegoMiniFig with inline constructors (the original constructed them in the initialiser
// list: zero vector, identity rotation).
struct sMiniFigVec3 : public Vector {
	sMiniFigVec3()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
	sMiniFigVec3& operator=(const Vector& p_v)
	{
		*(Vector*) this = p_v;
		return *this;
	}
};

struct sMiniFigQuat : public Quaternion {
	sMiniFigQuat()
	{
		Vector v = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		*(Vector*) this = v;
		m_w = 1.0f;
	}
	sMiniFigQuat& operator=(const Quaternion& p_q)
	{
		*(Quaternion*) this = p_q;
		return *this;
	}
};

// LEGO character (unit around 0x44f450, vtable 0x531be4). Provisional declaration.
// SIZE 0x198
// VTABLE: LEGORACERS2 0x531be4
class cLegoMiniFig : public cObject {
public:
	void ModeNoAnimation(float p_time); // PS2 name (no PC body; return type not attested)
	cLegoMiniFig(sMiniFigDesc* p_desc); // 0x44f450
	~cLegoMiniFig();                    // 0x44f560
	int UpdateObject(float p_time);   // VTable0x18: vtable+0x18 (0x44f250)
	void InitialiseObject();            // vtable+0x10 (0x44ec50)
	void ShutDownObject();            // vtable+0x1c (0x44f0d0)
	void SetupLegodudeFootsteps();
	void InitialiseShield();
	int SpecialCameraControl(int p_a, int p_b); // VTable0x44: vtable+0x44 (0x450e40)
	// FUNCTION: LEGORACERS2 0x44f530
	virtual int GetObjectSize() { return sizeof(*this); } // vtable+0x50

	void PickHead(int p_a);
	void PickTorso(int p_a, int p_b);
	void PickLegs(int p_a);
	void PickExpression(int p_a);
	void PickFace(int p_a);
	void SetNextBuilderAnim(const char* p_name, float p_a, int p_b);
	void ChangeMiniFigMode(int p_state);
	void ForceMinifigPosition(const Vector* p_pos);
	void DoSeatPositionThing(const Vector* p_pos);
	void PositionFigHead();
	void ModeInitDriving();
	void ModeDriving(float p_time);
	void ModeBuilder(float p_time);
	void ModeOnFoot(float p_time);
	void ModeInitBuilder();
	void ModeInitCarBuilder();
	void ModeInitOnFoot();
	void ModeInitStanding();
	void TellMiniFigAboutCarHit(const Vector* p_vec);
	void ModeInitNoAnimation();
	void ModeStanding(float p_time);
	void MakeTheMiniFigLookSomewhereInteresting();
	void UpdateShield();
	void ModeCarBuilder(float p_time);
	void ShutdownShield();
	void FUN_00451540(float p_a);
	void ShutdownFootsteps();

	void TriggerShield(const sUnk0x08* p_a);
	void FUN_00451270(int p_a);
	void ResetForcedTexture();
	void ResetForcedMaterial();

	int m_state;                  // 0x58
	cMiniFigCar* m_unk0x5c;       // 0x5c
	int m_unk0x60;                // 0x60
	cLegoSkeleton* m_unk0x64;      // 0x64
	cLegoSkeleton* m_unk0x68;      // 0x68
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
	Vector m_unk0x18c;             // 0x18c
};

#endif // MINIFIG_H
