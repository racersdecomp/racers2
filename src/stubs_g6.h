#ifndef STUBS_G6_H
#define STUBS_G6_H

// Provisional declarations of classes and functions that the units 0x47e130 - 0x4815a0 call but that
// are not decompiled yet (worker g6). Placeholder bodies are in stubs_g6.cpp. Fold into stubs.h when
// integrating.

#include "stubs.h"
#include "objectlist.h"
#include "bonusgame.h"
#include "bonuspickup.h"
#include "camerarig.h"
#include "cinematiccamera.h"
#include "cinematicmanager.h"
#include "effectsmanager.h"
#include "flare.h"
#include "generalmobile.h"
#include "localisation.h"
#include "overlay.h"
#include "particlepool.h"
#include "secondaryfxmanager.h"
#include "terrain.h"
#include "unk679e34.h"
#include "spinner.h"
#include "controller.h"
#include "model.h"

// Real classes behind g6's provisional names.
inline cCinematicManager* FUN_0045ba20() { return cCinematicManager::FUN_0045ba20(); }
typedef cUnk0x45dc40 cEventBuffer;           // buffer allocated by cEvent0x53336c::FUN_004807d0 (0x30 bytes)
typedef cCameraRig cEventActor;              // actors addressed by events
typedef cScreenFade cUnk0x478dd0;
typedef cSecondaryFXManager sUnk0x5544a0;    // g_unk0x5544a0 (bonussupport.h)

// ---------------------------------------------------------------------------
// Event system (0x47c000 - 0x480360, called from event.cpp)
// ---------------------------------------------------------------------------

// Camera state copied by cCinematicCamera::FUN_0045bcc0, 0x5c bytes; it is also the state of a shot
// event (cEvent0x53336c::m_shot). The first dword is the shot kind (1 - 9 = the "$shot" tokens).
// SIZE 0x5c
struct sShotStateData {
	int m_kind;      // 0x00
	int m_unk0x04;   // 0x04
	int m_unk0x08;   // 0x08
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
	void* m_unk0x14; // 0x14 pointer to a position (an object's +0x58)
	int m_unk0x18;   // 0x18
	sVec3 m_unk0x1c; // 0x1c
	sVec3 m_unk0x28; // 0x28
	void* m_unk0x34; // 0x34
	float m_unk0x38; // 0x38
	sVec3 m_unk0x3c; // 0x3c
	void* m_unk0x48; // 0x48
	void* m_unk0x4c; // 0x4c
	void* m_unk0x50; // 0x50
	float m_unk0x54; // 0x54
	float m_unk0x58; // 0x58
};

extern void* g_unk0x5435c4;

// The flag bits of cObject::m_flags that the events set.
struct sFlagBits {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_bit4 : 1;
};

// The default shot state, copied into every shot event.

// The constructor copies the default (a rep movsd of 0x17 dwords).
// SIZE 0x5c
struct sShotState : public sShotStateData {
	sShotState() { *(sCineEntry*) this = g_unk0x56fa28; } // the default (cinematicmanager.h)
};


// Object with a position at +0x58 (the event list's actors).
class cEventObject : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	sVec3 m_pos; // 0x58
};

// Body of an object that has a cMobileBody at +0x58.
class cEventBody {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20(void* p_a) = 0;
	virtual void VTable0x24(void* p_a) = 0;

	cObject* m_owner; // 0x04
	int m_unk0x08;    // 0x08
};

// Object with an embedded body at +0x58.
class cEventMobile : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	cEventBody* FUN_inline_Body() { return (cEventBody*) ((char*) this + 0x58); }

	void FUN_004d7460() { ((cSpinner*) this)->FUN_004d7460(); } // (spinner.h)
	char m_unk0x58[0xc]; // 0x58 (the body)
	float m_unk0x64;     // 0x64
};

// Record of the table at 0x53e3c0, 0x344 bytes each (cf. sGameState::m_unk0x360).
struct sEventPlayerRec {
	char m_unk0x00[0x5c];
	int m_unk0x5c;
	char m_unk0x60[0x344 - 0x60];
};

struct sEventListInner {
	char m_unk0x00[0x58];
	int m_unk0x58;
};

// The event list the parser fills ("cEventList" in the script source).
class cEventList {
public:
	void FUN_0047fe40(int p_a);
	cEventObject* FUN_004801a0(int p_index);
	float FUN_0047d0b0(float p_a, int p_b);
	void FUN_00480060();
	void FUN_004800f0();
	void FUN_00480140(int p_a, int p_b, int p_c, int p_d, float p_e);
	void FUN_00480210(float p_a, float p_b);
	void FUN_00480270(float p_a, float p_b, float p_c);

	char m_unk0x00[0x60];
	sEventListInner* m_unk0x60; // 0x60
};



// The camera target of a shot: a cUnk0x54 (vtable 0x531c3c) whose slot 0x48 is the scalar deleting
// destructor.
class cShotTarget {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual ~cShotTarget() {}
};

// Objects reached through the globals 0x55448c and 0x5435c4.
class cUnk0x55448c {
public:
	float FUN_00439060();
};

extern cUnk0x55448c* g_unk0x55448c;
extern sUnk0x5544a0* g_unk0x5544a0;
int FUN_0045fe80(int p_a);

#endif // STUBS_G6_H
