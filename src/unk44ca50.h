#ifndef UNK44CA50_H
#define UNK44CA50_H

#include "maths.h"

// Small helper types whose methods live in the unit 0x44ca50 - 0x44cc60. They are used by the
// vehicle code in the units before it; their real names are unknown.

// Only the fields the methods touch are named; the object is bigger than 0x18 bytes.
struct sUnk0x44cb90 {
	void FUN_0044cb90(); // reset

	float m_unk0x00;  // 0x00
	float m_unk0x04;  // 0x04
	int m_unk0x08;    // 0x08, not touched by the reset
	Vector m_unk0x0c;  // 0x0c
};

// The object a cMagnaTrack points at: a vehicle. Only the touched fields are declared.
struct sUnk0x44cbe0Owner {
	char m_unk0x00[0xd8];
	unsigned int m_flags;   // 0xd8
	char m_unk0xdc[0x18];
	short m_unk0xf4;        // 0xf4
};

// Countdown with a fade value; sets and clears bit 2 of the owner's flags while it runs.
// PS2 cMagnaTrack (MagnaTrack.cpp: Update and the two statics; its constructor is 0x44cb80).
struct cMagnaTrack {
	cMagnaTrack(); // 0x44cb80 (PS2 cMagnaTrack::cMagnaTrack): zeroes the three members

	static const float m_MaxTimer; // PS2 cMagnaTrack::m_MaxTimer (0x531b04; dead-stripped on PS2)
	static float m_MaxTimerInv;    // PS2 cMagnaTrack::m_MaxTimerInv (0x56ecc8; dead-stripped on PS2)

	void Update(); // update

	float m_timer;              // 0x00
	float m_fade;               // 0x04
	sUnk0x44cbe0Owner* m_owner; // 0x08
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void Reset(); // PS2-DECL: cMagnaTrack::Reset()
};

#endif // UNK44CA50_H
