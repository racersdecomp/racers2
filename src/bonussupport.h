#ifndef BONUSSUPPORT_H
#define BONUSSUPPORT_H

#include "gmglobals.h"
#include "objectlist.h"
#include "animmaster.h"
#include "secondaryfxmanager.h"
#include "skelmobile.h"
#include "startlights.h"
#include "terrain.h"
#include "aisupervisor.h"

struct cOverlay;
struct sVec2;

// Declarations of not-yet-decompiled classes that the bonus-game units (cSandyBonusGame ...) call
// into. Names and signatures are guesses from the call sites. Placeholder bodies are in
// stubs_g14.cpp.

// Sound / animation loop object of a person (the pointer at +0x1e4).
typedef cAnimMaster cBonusLoops; // animmaster.h

// A character that is picked up and dropped off (name "pickup%i"), the kart's driver (cBonusKart
// 0x1f8) and the drop-off markers ("target%i", only their position / rotation is read): walking
// skeleton objects, cWalkerSkeleton (skelmobile.h; the concrete subclass is not known). bonusgame.h /
// bonuspeople.h declare the pointers through this name.
typedef cWalkerSkeleton cBonusPerson;

// Sound or speech playing object returned by FUN_0047f990.
class cEventList;
typedef cEventList cBonusSound; // (scripttrigger.h; g13's cutscene.h)

// Sink behind the 0x80 member of gpRenderer (renderer / sound?).
class cBonusSink {
public:
	virtual int VTable0x00(int p_a, int p_b, void* p_c, int p_d);
};

struct sBonusListener {
	char m_unk0x00[0x10]; // 0x00
	Vector m_unk0x10;      // 0x10
};

// FUN_0047e360 (unk5331f0.h) returns the marker singleton; its m_node (0x7c) is read as an sBonusListener.

// FUN_0047f990 (startlights.h, returns void*) returns a cBonusSound.

// Heads-up display behind g_unk0x5544a0 (+0x58).
// The object at 0x5544a0 is the cSecondaryEffectsManager; its m_unk0x58 is the screen fade.
typedef cSecondaryEffectsManager cUnk0x5544a0;

// Per-player slot of the structure at 0x53e3c0, 0x344 bytes.

// Kart / player object (type 1 in the object list at 0x53e3c0 + 0x28; also cBonusGameManager::m_unk0xe0, the
// cUnk0xe0 of bonusgame.h). It is the AI / player object (cLegoRacer, w/g47). Layout is mostly unknown;
// only the virtual slots used by the bonus games are typed.
class cCamera;
class cBonusKart {
public:
	void FreezePlayer(int p_a) { ((cLegoRacer*) this)->FreezePlayer(p_a); } // (aisupervisor.h)
	void SetIgnoreControllerInputs(int p_a) { ((cLegoRacer*) this)->SetIgnoreControllerInputs(p_a); }
	unsigned char* GetControlData(int p_a); // inline in bonusgame.h (cWeaponOwner's)

	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c(float p_a);
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual Vector* VTable0x54();
	virtual Quaternion* VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74(int p_a);

	char m_unk0x04[0x58 - 0x04];    // 0x04
	int m_unk0x58;                  // 0x58: player index (into gpRaceData->m_unk0x360)
	char m_unk0x5c[0xa8 - 0x5c];    // 0x5c
	cCamera* m_unk0xa8;             // 0xa8
	char m_unk0xac[0xdc - 0xac];    // 0xac
	int m_unk0xdc;                  // 0xdc
	char m_unk0xe0[0x110 - 0xe0];   // 0xe0
	float m_unk0x110;               // 0x110
	char m_unk0x114[0x1e8 - 0x114]; // 0x114
	cGeneralMobile* m_unk0x1e8;     // 0x1e8 the kart's body (cLegoRacer::m_unk0x1e8)
	char m_unk0x1ec[0x1f8 - 0x1ec]; // 0x1ec
	cBonusPerson* m_unk0x1f8;       // 0x1f8: the driver
};

// gpRaceData: sGameState (terrain.h; m_count, m_karts, m_unk0x360).


#endif // BONUSSUPPORT_H
