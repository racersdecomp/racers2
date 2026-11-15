#ifndef MECH_H
#define MECH_H

#include "aisupervisor.h"
#include "unk447190.h"
#include "minifig.h"
#include "pickup.h"

// Unit 0x445bd0 - 0x447190: the "BIG STOMPY MECH RACER" of the Mars levels (strings "game data\animation\bluemech\bluemech.*",
// "game data\sounds\mars\bluemech\*.vag", "cMechAIObject"). Two classes: the AI object cAIObject0x445ef0 (aisupervisor.h,
// SIZE 0x228, vtable 0x53175c, made by FUN_004487b0 for kind 2) which owns a body, cMechBody (SIZE 0x3a0, vtable 0x531708 with the
// mobile body's vtable 0x5316b8 at +0x58). All names are guesses.

// One footstep trigger of the body: a time in the animation, a spare float and the sound index.
struct sMechStep {
	float m_unk0x00; // 0x00
	float m_unk0x04; // 0x04
	int m_unk0x08;   // 0x08
};

// The body of the mech. Derived from cSkelMobile (cluster ci-ui, 0x452460; cMiniFigBase is the stand-in), which is why
// the members from 0x18c are declared here and the methods of cMiniFigPart (the same base) are reached by casting.
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531708 cObject
// VTABLE: LEGORACERS2 0x5316b8 cMobileBody
class cMechBody : public cMiniFigBase {
public:
	cMechBody(sGeneralMobileDesc* p_desc); // 0x445ec0

	virtual void VTable0x3c(const sName24* p_name, void* p_data); // 0x4466c0 (cObject slot 15)
	virtual int VTable0x44(int p_a, int p_b);                     // 0x446350
	virtual int VTable0x50() { return sizeof(*this); }            // 0x445ee0 (folded with cMiniFigPart's)

	cMiniFigPart* FUN_inline_Part() { return (cMiniFigPart*) this; }
	cUnk0x58Body* FUN_inline_Body() { return (cUnk0x58Body*) ((char*) this + 0x58); }

	char m_unk0x18c[0x1e4 - 0x18c];     // 0x18c
	cUnk0x4c5560* m_unk0x1e4;           // 0x1e4 animation controller
	char m_unk0x1e8[0x2a4 - 0x1e8];     // 0x1e8
	cAIObject* m_unk0x2a4;              // 0x2a4 the driver (set by 0x4524c0)
	char m_unk0x2a8[0x304 - 0x2a8];     // 0x2a8
	int m_unk0x304;                     // 0x304
	int m_unk0x308;                     // 0x308 number of voices
	cSoundVoice* m_unk0x30c[6];         // 0x30c
	char m_unk0x324[0x338 - 0x324];     // 0x324
	int m_unk0x338;                     // 0x338 number of steps
	sMechStep m_unk0x33c[6];            // 0x33c
	char m_unk0x384[0x39c - 0x384];     // 0x384
	cAIObject0x445ef0* m_unk0x39c;      // 0x39c
};

#endif // MECH_H
