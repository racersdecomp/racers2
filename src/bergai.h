#ifndef BERGAI_H
#define BERGAI_H

#include "generalmobile.h"
#include "animmaster.h"
#include "skelmobile.h"
#include "model.h"
#include "soundmanager.h"

// Unit 0x43ddd0 - 0x43e9f0: "The Berg" (theberg.skn / .bsb / .md2, "BIG BERG RACER"), a character that
// is driven by the AI object base class (constructor 0x4484b0, declared by another worker in
// unk447190.h as cUnk0x4484b0 - this is a provisional copy, fold the two together when merging).
// The AI object (cBergAIObject, name from the string) owns a body object (cBergBody, 0x3a0 bytes)
// that it creates, plus two animation loops (IDLE_LOOP, RUN_LOOP) it blends between.
// All class names other than cBergAIObject are guesses.


// The animation controller at body+0x1e4 (also AI object +0x1f8; skelmobile.h m_unk0x1e4).
typedef cAnimMaster cUnk0x1e4Anim;

// The state of the AI's controls (FUN_0044a4f0 returns it).
union sAIInput {
	unsigned int m_flags; // bit 8 / 9: buttons
	struct {
		char m_unk0x00;
		char m_unk0x01;
		signed char m_axis; // 0x02
		char m_unk0x03;
	} m_bytes;
};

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
extern sGeneralMobileDesc g_unk0x56cdb8;

// The Berg's body is a cSkelMobile (constructor 0x452460, skelmobile.h); 0x3a0 bytes in total.
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531370 cObject
// VTABLE: LEGORACERS2 0x531320 cSkelBodyBase
class cBergBody : public cSkelMobile {
public:
	cBergBody(sGeneralMobileDesc* p_desc);                    // 0x43e0c0
	int VTable0x44(int p_a, int p_b);                         // 0x43e450

	// The footstep sound state overlays cSkelMobile's 0x304 - 0x354.
	sBergVoice* FUN_inline_Voice() { return (sBergVoice*) &m_unk0x304; }

	cBergAIObject* m_ai; // 0x39c
};

// Base class of the AI objects, constructor 0x4484b0 (vtable 0x5318b0), 0x1fc bytes. Provisional
// copy of cUnk0x4484b0 in unk447190.h.
class cUnk0x4484b0 : public cObject {
public:
	cUnk0x4484b0(sObjectDesc* p_desc);

	virtual int VTable0x50() { return 0; }
	virtual sVec3* VTable0x54() { return 0; }
	virtual sQuat* VTable0x58() { return 0; }
	virtual void VTable0x5c(sVec3* p_pos, int p_update) {}
	virtual void VTable0x60(sQuat* p_rot, int p_update) {}
	virtual void VTable0x64() {}
	virtual void VTable0x68(int p_a) {}
	virtual void VTable0x6c(float p_a) {}
	virtual void VTable0x70() {}
	virtual void VTable0x74(int p_a) {}
	virtual void VTable0x78() {}
	virtual void VTable0x7c(int p_a) {}
	virtual void VTable0x80(int p_a, float p_b, int* p_c) {}

	void FUN_00448980();
	void FUN_00448f40();
	int FUN_00448fc0(float p_time);
	void FUN_00449750(int p_a, int p_b, float p_c, float p_d);
	void FUN_004496d0(void* p_a, void* p_b);
	sAIInput* FUN_0044a4f0(int p_index);

	char m_unk0x58[0x60 - 0x58];    // 0x58
	int m_unk0x60;                  // 0x60
	char m_unk0x64[0x90 - 0x64];    // 0x64
	sName24 m_unk0x90;              // 0x90
	char m_unk0xa8[0xdc - 0xa8];    // 0xa8
	int m_unk0xdc;                  // 0xdc state
	char m_unk0xe0[0x130 - 0xe0];   // 0xe0
	sVec3 m_unk0x130;               // 0x130
	sQuat m_unk0x13c;               // 0x13c
	sVec3 m_unk0x14c;               // 0x14c
	sQuat m_unk0x158;               // 0x158
	char m_unk0x168[0x1e8 - 0x168]; // 0x168
	cBergBody* m_unk0x1e8;          // 0x1e8
	char m_unk0x1ec[0x1f4 - 0x1ec]; // 0x1ec
	cBergBody* m_body;              // 0x1f4
	cUnk0x1e4Anim* m_anim;          // 0x1f8
};

// SIZE 0x228
// VTABLE: LEGORACERS2 0x5313c4
class cBergAIObject : public cUnk0x4484b0 {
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

	int m_unk0x1fc;      // 0x1fc IDLE_LOOP handle
	int m_unk0x200;      // 0x200
	int m_unk0x204;      // 0x204 RUN_LOOP handle
	char m_unk0x208[0x214 - 0x208];
	sVec3 m_unk0x214;    // 0x214
	float m_unk0x220;    // 0x220
	float m_unk0x224;    // 0x224
};

#endif // BERGAI_H
