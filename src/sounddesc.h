#ifndef SOUNDDESC_H
#define SOUNDDESC_H

#include "soundmanager.h"

// sSoundDesc (soundmanager.h) as the weapon units and the impact sounds build it: an inline
// constructor copies the owner name, sample name and file name and sets the defaults. The 0x98
// bytes at 0x30 of sSoundDesc are an sFileName (0x30) followed by an String24 (0xb0, "Empty").
// Same layout as sImpactSoundDesc in the main checkout's impactsounds.h.
// The name is the original's (PS2: SfxAddSound takes an sInitSoundEffect*): it enters the .bss order key of
// every function-local static of this type (rule D17; cFireWork::Initialise's statics, b213).
// SIZE 0x118
struct sInitSoundEffect {
	sInitSoundEffect(const String24& p_ownerName, const String24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(1), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0x114 = 0; // after the array: the original stores 0xec..0x114 in address order (tools/datacheck LAYOUT)
		m_unk0xb0 = String24("Empty");
	}

	// The same with the strings: keeps the arguments of a GLOBAL-annotated definition call-free.
	sInitSoundEffect(const char* p_ownerName, const char* p_name, const char* p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(1), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0), m_unk0x114(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0xb0 = String24("Empty");
	}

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
	int m_unk0xec;           // 0xec
	int m_unk0xf0;           // 0xf0
	int m_unk0xf4;           // 0xf4
	int m_unk0xf8;           // 0xf8
	float m_unk0xfc[6];      // 0xfc (float as in sSoundDesc: float zeros are their own constant, 0x48dbf0)
	int m_unk0x114;          // 0x114
};

#endif // SOUNDDESC_H
