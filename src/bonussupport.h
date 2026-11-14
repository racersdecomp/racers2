#ifndef BONUSSUPPORT_H
#define BONUSSUPPORT_H

#include "objectlist.h"

class cUnk0xe0;

// Declarations of not-yet-decompiled classes that the bonus-game units (cBonusPeople ...) call
// into. Names and signatures are guesses from the call sites. Placeholder bodies are in
// stubs_g14.cpp.

// The physical part of a moving game object, at +0x58 of the objects below (the original's
// cGeneralMobile / cMobileBody, see generalmobile.h on the integration branch; replace this class
// with it on integration). Only the slots used so far are typed.
class cBonusBody {
public:
	virtual int VTable0x00(int p_a);
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual sVec3* VTable0x14();         // position
	virtual sMatrix33* VTable0x18();     // orientation matrix
	virtual sQuat* VTable0x1c();         // rotation
	virtual void VTable0x20(sVec3* p_pos);
	virtual void VTable0x24(sQuat* p_rot);

	int m_unk0x04;               // 0x04
	int m_unk0x08;               // 0x08
	sUnk0x54Flags m_unk0x0c;     // 0x0c
	char m_unk0x10[0x128 - 0x10]; // 0x10
};

// Sound / animation loop object of a person (the pointer at +0x1e4).
class cBonusLoops {
public:
	void FUN_004c55f0(const char* p_name, int p_index);
};

// A character that is picked up and dropped off (name "pickup%i"). Size at least 0x2ec.
class cBonusPerson : public cObject {
public:
	void FUN_00452a40(sQuat* p_rot);
	void FUN_004c24b0(sVec3* p_vec);

	cBonusBody m_body;               // 0x58
	char m_unk0x180[0x18c - 0x180];  // 0x180
	unsigned int m_unk0x18c;         // 0x18c
	char m_unk0x190[0x1e4 - 0x190];  // 0x190
	cBonusLoops* m_unk0x1e4;         // 0x1e4
	char m_unk0x1e8[0x2e8 - 0x1e8];  // 0x1e8
	int m_unk0x2e8;                  // 0x2e8
};

// Radar / map marker (objects behind cBonusGame::m_unk0x108 ...).
class cBonusMarker {
public:
	void FUN_004b2e20(int p_visible);
	void FUN_004b2e40(void* p_pos);
	void FUN_004b3060(float p_angle);
};

// Sound or speech playing object returned by FUN_0047f990.
class cBonusSound {
public:
	int FUN_004801c0();
	void FUN_0047fa00(cUnk0xe0* p_player, int p_a);
};

// Sink behind the 0x80 member of g_unk0x549dfc (renderer / sound?).
class cBonusSink {
public:
	virtual int VTable0x00(int p_a, int p_b, void* p_c, int p_d);
};

struct sBonusListener {
	char m_unk0x00[0x10]; // 0x00
	sVec3 m_unk0x10;      // 0x10
};

class cUnk0x47e360 {
public:
	char m_unk0x00[0x7c];        // 0x00
	sBonusListener* m_unk0x7c;   // 0x7c
};

cUnk0x47e360* FUN_0047e360();
cBonusSound* FUN_0047f990(const char* p_name);

// Heads-up display behind g_unk0x5544a0 (+0x58).
class cBonusHud {
public:
	void FUN_00478dd0(int p_a, int p_b);
};

class cUnk0x5544a0 {
public:
	char m_unk0x00[0x58]; // 0x00
	cBonusHud* m_unk0x58; // 0x58
};

extern cUnk0x5544a0* g_unk0x5544a0;

// Per-player slot of the structure at 0x53e3c0, 0x344 bytes.
struct sBonusPlayerSlot {
	sVec3 m_unk0x00;           // 0x00
	char m_unk0x0c[0x344 - 0x0c]; // 0x0c
};

struct sUnk0x53e3c0 {
	char m_unk0x00[0x360];            // 0x00
	sBonusPlayerSlot m_unk0x360[8];   // 0x360 (the real extent is not known)
};

extern sUnk0x53e3c0* g_unk0x53e3c0;

#endif // BONUSSUPPORT_H
