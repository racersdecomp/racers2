#ifndef STUBS_G6_H
#define STUBS_G6_H

// Provisional declarations of classes and functions that the units 0x47e130 - 0x4815a0 call but that
// are not decompiled yet (worker g6). Placeholder bodies are in stubs_g6.cpp. Fold into stubs.h when
// integrating.

#include "gmglobals.h"
#include "stubs.h"
#include "objectlist.h"
#include "bonusgame.h"
#include "bonuspickup.h"
#include "camerarig.h"
#include "cinematiccamera.h"
#include "cinematicmanager.h"
#include "effectsmanager.h"
#include "smokeparticles.h"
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
inline cCinematicDirector* Instance() { return cCinematicDirector::Instance(); }
typedef cCinematicSpline cEventBuffer;           // buffer allocated by cCinematicEvent::MakePath (0x30 bytes)
typedef cScriptActor cEventActor;              // actors addressed by events
typedef cEffectScreenFades cUnk0x478dd0;
typedef cSecondaryEffectsManager sUnk0x5544a0;    // g_unk0x5544a0 (bonussupport.h)

// ---------------------------------------------------------------------------
// Event system (0x47c000 - 0x480360, called from event.cpp)
// ---------------------------------------------------------------------------

// Camera state copied by cCinematicCamera::FUN_0045bcc0, 0x5c bytes; it is also the state of a shot
// event (cCinematicEvent::m_shot). The first dword is the shot kind (1 - 9 = the "$shot" tokens).
// SIZE 0x5c
struct sShotStateData {
	int m_kind;      // 0x00
	int m_unk0x04;   // 0x04
	int m_unk0x08;   // 0x08
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
	void* m_unk0x14; // 0x14 pointer to a position (an object's +0x58)
	int m_unk0x18;   // 0x18
	Vector m_unk0x1c; // 0x1c
	Vector m_unk0x28; // 0x28
	void* m_unk0x34; // 0x34
	float m_unk0x38; // 0x38
	Vector m_unk0x3c; // 0x3c
	void* m_unk0x48; // 0x48
	void* m_unk0x4c; // 0x4c
	void* m_unk0x50; // 0x50
	float m_unk0x54; // 0x54
	float m_unk0x58; // 0x58
};

extern void* gpNULLCamera;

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
	sShotState() { *(sCineEntry*) this = cCinematicOperator::m_ClearShot; } // the default (cinematicmanager.h)
};


// Object with a position at +0x58 (the event list's actors).
class cEventObject : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	Vector m_pos; // 0x58
};

// Body of an object that has a cMobilePhysics at +0x58.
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

	void CalculateRotationQuat() { ((cSpinner*) this)->CalculateRotationQuat(); } // (spinner.h)
	char m_unk0x58[0xc]; // 0x58 (the body)
	float m_unk0x64;     // 0x64
};

// Record of the table at 0x53e3c0, 0x344 bytes each (cf. sGameState::m_unk0x360).
struct sEventPlayerRec {
	char m_unk0x00[0x5c];
	int m_unk0x5c;
	char m_unk0x60[0x344 - 0x60];
};

// The event list the parser fills ("cEventList" in the script source): the cutscene (cutscene.h).
class cEventList;
// cEventList (eventlist.h) is the same object; the events use it as the cEventList.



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
class cTextBoxManager; // textbox.h
typedef cTextBoxManager cUnk0x55448c;

int mywcslen(const short* p_text); // voiceplayer.cpp

#endif // STUBS_G6_H
