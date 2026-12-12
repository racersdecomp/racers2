#ifndef IMPACTSOUNDS_H
#define IMPACTSOUNDS_H

#include "objectlist.h"

#include "soundmanager.h"

// Plays the collision sounds "Game Data\Sounds\impacts\Col01.vag" - "Col14.vag". Created with new
// by 0x409130 (not through a factory); the pointer is at 0x5544c8 (used by 0x4457bb). The name
// is a guess.
// SIZE 0xdc
// VTABLE: LEGORACERS2 0x531120
class cCollisionSFXManager : public cObject {
public:
	cCollisionSFXManager(sObjectDesc* p_desc);

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	int UpdateObject(float p_time) { return 0; } // VTable0x18: 0x4047a0 in the original: xor eax, eax; ret 4
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x43ca00
	virtual int GetObjectSize() { return sizeof(*this); }

	void StartCollSFX(int p_index, const Vector* p_pos, float p_speed);
	float CalculateImpactVolume(float p_speed);

	int m_count;                  // 0x58
	cSoundVoice* m_voices[0x20];  // 0x5c
	void CalculateSlideVolume(float); // PS2 (no PC body; return type assumed)
};

#endif // IMPACTSOUNDS_H
