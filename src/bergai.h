#ifndef BERGAI_H
#define BERGAI_H

#include "generalmobile.h"
#include "minifig.h"
#include "animmaster.h"
#include "skelmobile.h"
#include "model.h"
#include "soundmanager.h"
#include "aiinput.h"
#include "aisupervisor.h"

// Unit 0x43ddd0 - 0x43e9f0: "The Berg" (theberg.skn / .bsb / .md2, "BIG BERG RACER"), a character that
// is driven by an AI object derived from cAIObject (aisupervisor.h, constructor 0x4484b0, vtable 0x5318b0, 0x1f4
// bytes; 0x43e0e0 calls 0x4484b0, and its vtable 0x5313c4 keeps cAIObject's slots 15 and 20 - 22 like the mech
// driver cAIObject0x445ef0's 0x53175c). The AI object (cBergAIObject: 0x43e100 names the object "cBergAIObject")
// owns a body object (cBergBody, a cSkelMobile, 0x3a0 bytes) that it creates, plus two animation loops (IDLE_LOOP,
// RUN_LOOP) it blends between. The factory registered under the same string (0x543564) creates the racing driver
// cAIController (aicontroller.h), a different class: which of the two the original called cBergAIObject is open.
// All other class names are guesses.


// The animation controller at body+0x1e4 (also AI object +0x1f8; skelmobile.h m_unk0x1e4).
typedef cAnimMaster cUnk0x1e4Anim;

// The state of the AI's controls (FUN_0044a4f0 returns it): aiinput.h sAIInput.

// The position / rotation part of a body (at +0x58 of the body, the secondary vtable 0x531320).
class cUnk0x58Part {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14(); // position
	virtual void VTable0x18();
	virtual sQuat* VTable0x1c(); // rotation
	virtual void VTable0x20(sVec3* p_pos);
	virtual void VTable0x24(sQuat* p_rot);
};

// Footstep sound state at body+0x304.
struct sBergVoice {
	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04
	cSoundVoice* m_voice;    // 0x08
	char m_unk0x0c[0x34 - 0x0c];
	int m_unk0x34;           // 0x34
	int m_unk0x38;           // 0x38
	float m_unk0x3c;         // 0x3c
	int m_unk0x40;           // 0x40
	float m_unk0x44;         // 0x44
	float m_unk0x48;         // 0x48
	int m_unk0x4c;           // 0x4c
};

class cBergAIObject;
// The Berg's body description (filled by the static initialiser 0x43dee0): a character body
// description with its own scale values.
struct sBergBodyDesc : public sMiniFigBodyDesc {
	sBergBodyDesc(const char* p_skn, const char* p_bsb, const char* p_md2);
};

extern sBergBodyDesc g_unk0x56cdb8;

// The Berg's body is a cSkelMobile (constructor 0x452460, skelmobile.h); 0x3a0 bytes in total.
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531370 cObject
// VTABLE: LEGORACERS2 0x531320 cMobileBody
class cBergBody : public cSkelMobile {
public:
	cBergBody(sSkeletonDesc* p_desc);                         // 0x43e0c0
	// FUNCTION: LEGORACERS2 0x445ee0 FOLDED
	virtual int VTable0x50() { return sizeof(*this); }        // 0x445ee0
	int VTable0x44(int p_a, int p_b);                         // 0x43e450

	// The footstep sound state overlays cSkelMobile's 0x304 - 0x354.
	sBergVoice* FUN_inline_Voice() { return (sBergVoice*) &m_footsteps; }

	cBergAIObject* m_ai; // 0x39c
};

// SIZE 0x228
// VTABLE: LEGORACERS2 0x5313c4
class cBergAIObject : public cAIObject {
public:
	cBergAIObject(sObjectDesc* p_desc);            // 0x43e0e0
	void FUN_004a2f10();                           // slot 4 (0x43e100): create the body
	int VTable0x18(float p_time);                  // slot 6 (0x43e370)
	void FUN_004a2fe0();                           // slot 7 (0x43e330)
	int VTable0x50() { return sizeof(*this); }     // 0x445f30 (shared)
	void VTable0x60(sQuat* p_rot, int p_update);   // slot 24 (0x43e710)
	void VTable0x70();                             // slot 28 (0x43e4a0)

	void FUN_0043e480(int p_state);
	void FUN_0043e500();
	void FUN_0043e510(float p_time);
	void FUN_0043e5b0();
	void FUN_0043e5c0(float p_time);
	void FUN_0043e770();
	void FUN_0043e980();
	void* FUN_0043e9b0();
	void* FUN_0043e9c0();
	// cAIObject's other slots (not decompiled for this class; empty here).
	void VTable0x5c(sVec3* p_pos, int p_flag); // 0x446640 (the original shares cAIObject0x445ef0's function)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x64() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x68(float p_a) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x6c(float p_a) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x74(int p_flag) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x78() {}
	void VTable0x7c(int p_flag) { FUN_0044a550(p_flag); } // 0x446630 (shared with cAIObject0x445ef0)
	// FUNCTION: LEGORACERS2 0x4aefe0 FOLDED
	void VTable0x80(int p_a, float p_b, int* p_c) {}

	cBergBody* m_body;    // 0x1f4
	cUnk0x1e4Anim* m_anim; // 0x1f8
	int m_unk0x1fc;      // 0x1fc IDLE_LOOP handle
	int m_unk0x200;      // 0x200
	int m_unk0x204;      // 0x204 RUN_LOOP handle
	char m_unk0x208[0x214 - 0x208];
	sVec3 m_unk0x214;    // 0x214
	float m_unk0x220;    // 0x220
	float m_unk0x224;    // 0x224
};

#endif // BERGAI_H
