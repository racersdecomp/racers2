#ifndef LEGOSTOMPER_H
#define LEGOSTOMPER_H

#include "skeleton.h"

class cSoundVoice;

// Unit 0x4919c0 - 0x493450: cLegoStomperMech, a skeleton-animated Mars bonus-level mech (the name
// picks the model kind: BLUE / BEAST / HOPPER / TREX / STEG) that plays footstep sounds and kicks up
// dust at set animation times. Derives cSkeleton and overrides slots 4, 6, 7 and 0x50.

// The static sound descriptions in cLegoStomperMech::InitialiseObject are destroyed at exit through an empty
// destructor (the original registers 14 trivial atexit handlers, 0x493160 - 0x493230).
// Layout and values = sInitSoundEffect (sounddesc.h); only the TYPES of five always-zero fields differ.
// match-only: m_unk0xec / f0 / f4 / f8 / 114 are declared float here. With all twelve zero fields int (as in
// sInitSoundEffect, which matches elsewhere) the constant 0 takes ebx in this function and the sound manager
// pointer goes to the stack; the original keeps the pointer in ebx and zeroes through a per-block eax. Seven int
// zeros per description (m_unk0xd4 + m_unk0xfc[6]) is the most that leaves ebx to the pointer (8 flips it); the
// float zeros reuse the zero register, so the code is the original's. The true lever is not known.
struct sStomperSound {
	sStomperSound(const String24& p_ownerName, const String24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(1), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f),
		  m_unk0xec(0.0f), m_unk0xf0(0.0f), m_unk0xf4(0.0f), m_unk0xf8(0.0f), m_unk0x114(0.0f)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0xb0 = String24("Empty");
	}
	~sStomperSound() {}

	String24 m_ownerName;     // 0x00
	String24 m_name;          // 0x18
	sFileName m_file;        // 0x30
	String24 m_unk0xb0;       // 0xb0
	float m_volume;          // 0xc8
	float m_pan;             // 0xcc
	float m_pitch;           // 0xd0
	int m_unk0xd4;           // 0xd4
	int m_unk0xd8;           // 0xd8
	int m_unk0xdc;           // 0xdc
	unsigned int m_priority; // 0xe0
	float m_unk0xe4;         // 0xe4
	float m_unk0xe8;         // 0xe8
	float m_unk0xec;         // 0xec
	float m_unk0xf0;         // 0xf0
	float m_unk0xf4;         // 0xf4
	float m_unk0xf8;         // 0xf8
	int m_unk0xfc[6];        // 0xfc
	float m_unk0x114;        // 0x114
};

// One footstep: dust amount (0 = none), the sound played and the animation time that triggers it.
struct sStomperStep {
	float m_dust;           // 0x00
	cSoundVoice* m_sound;   // 0x04
	float m_time;           // 0x08
};

// UNSURE-NAME: cLegoStomperMech::m_type, named after the model-name prefixes InitialiseObject tests.
enum eStomperType {
	tStomperTypeUnknown = 0,
	tStomperTypeBlue = 1,
	tStomperTypeHopper = 2,
	tStomperTypeBeast = 3,
	tStomperTypeTRex = 4,
	tStomperTypeSteg = 5
};

// SIZE 0x31c
// VTABLE: LEGORACERS2 0x53423c cObject
// VTABLE: LEGORACERS2 0x5341ec cMobilePhysics
class cLegoStomperMech : public cSkeleton {
public:
	cLegoStomperMech(sInitSkeleton& p_desc); // 0x491a60, out of line

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int GetObjectSize(); // VTable0x50

	int m_type;               // 0x2a4 1 BLUE, 2 HOPPER, 3 BEAST, 4 TREX, 5 STEG, 0 unknown
	int m_stepCount;          // 0x2a8
	int m_stepIndex;          // 0x2ac
	int m_unk0x2b0;           // 0x2b0
	sStomperStep m_steps[8];  // 0x2b4
	int m_wrapped;            // 0x314
	float m_wrapTime;         // 0x318
};

// VTABLE: LEGORACERS2 0x534290
class cRegisterLegoStomperMech : public cObjectFactory {
public:
	cRegisterLegoStomperMech(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4933f0
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cLegoStomperMech(*(sInitSkeleton*) p_desc); }
};

extern cObjectFactory* g_unk0x5490ec;

extern cRegisterLegoStomperMech g_legoStomperMechFactory;

#endif // LEGOSTOMPER_H
