#ifndef BONUSSUPPORT_H
#define BONUSSUPPORT_H

#include "gmglobals.h"
#include "objectlist.h"
#include "animmaster.h"
#include "secondaryfxmanager.h"
#include "skeleton.h"
#include "startlights.h"
#include "terrain.h"
#include "aisupervisor.h"

class cBonusPerson;
struct sOverlaySprite;
struct sVec2;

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
typedef cAnimMaster cBonusLoops; // animmaster.h

// A character that is picked up and dropped off (name "pickup%i"). Size at least 0x2ec.
class cBonusPerson : public cObject {
public:
	void FUN_00452a40(sQuat* p_rot);
	void FUN_004c24b0(const sVec3* p_vec) { ((cSkeleton*) this)->FUN_004c24b0(p_vec); } // a cSkeleton method

	cBonusBody m_body;               // 0x58
	char m_unk0x180[0x18c - 0x180];  // 0x180
	unsigned int m_unk0x18c;         // 0x18c
	char m_unk0x190[0x1e4 - 0x190];  // 0x190
	cBonusLoops* m_unk0x1e4;         // 0x1e4
	char m_unk0x1e8[0x2e8 - 0x1e8];  // 0x1e8
	int m_unk0x2e8;                  // 0x2e8
};

// Sound or speech playing object returned by FUN_0047f990.
class cCutscene;
typedef cCutscene cBonusSound; // (scripttrigger.h; g13's cutscene.h)

// Sink behind the 0x80 member of g_unk0x549dfc (renderer / sound?).
class cBonusSink {
public:
	virtual int VTable0x00(int p_a, int p_b, void* p_c, int p_d);
};

struct sBonusListener {
	char m_unk0x00[0x10]; // 0x00
	sVec3 m_unk0x10;      // 0x10
};

// FUN_0047e360 (unk5331f0.h) returns the marker singleton; its m_node (0x7c) is read as an sBonusListener.

// FUN_0047f990 (startlights.h, returns void*) returns a cBonusSound.

// Heads-up display behind g_unk0x5544a0 (+0x58).
// The object at 0x5544a0 is the cSecondaryFXManager; its m_unk0x58 is the screen fade.
typedef cSecondaryFXManager cUnk0x5544a0;

// Per-player slot of the structure at 0x53e3c0, 0x344 bytes.

// Kart / player object (type 1 in the object list at 0x53e3c0 + 0x28; also cBonusGame::m_unk0xe0, the
// cUnk0xe0 of bonusgame.h). It is the AI / player object (cAIObject, w/g47). Layout is mostly unknown;
// only the virtual slots used by the bonus games are typed.
class cCamera;
class cBonusKart {
public:
	void FUN_004496a0(int p_a) { ((cAIObject*) this)->FUN_004496a0(p_a); } // (aisupervisor.h)
	void FUN_0044a550(int p_a) { ((cAIObject*) this)->FUN_0044a550(p_a); }
	unsigned char* FUN_0044a4f0(int p_a); // inline in bonusgame.h (cWeaponOwner's)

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
	virtual sVec3* VTable0x54();
	virtual sQuat* VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74(int p_a);

	char m_unk0x04[0x58 - 0x04];    // 0x04
	int m_unk0x58;                  // 0x58: player index (into g_unk0x53e3c0->m_unk0x360)
	char m_unk0x5c[0xa8 - 0x5c];    // 0x5c
	cCamera* m_unk0xa8;             // 0xa8
	char m_unk0xac[0xdc - 0xac];    // 0xac
	int m_unk0xdc;                  // 0xdc
	char m_unk0xe0[0x110 - 0xe0];   // 0xe0
	float m_unk0x110;               // 0x110
	char m_unk0x114[0x1e8 - 0x114]; // 0x114
	cBonusPerson* m_unk0x1e8;       // 0x1e8
	char m_unk0x1ec[0x1f8 - 0x1ec]; // 0x1ec
	cBonusPerson* m_unk0x1f8;       // 0x1f8: the driver
};

// g_unk0x53e3c0: sGameState (terrain.h; m_count, m_karts, m_unk0x360).

// cBonusPerson is a cSkelMobile: FUN_00452a40 forwards inline (skelfwd.h).
#define BONUSSUPPORT_H_DONE
#include "skelfwd.h" // (emitted once skelmobile.h is also included)

#endif // BONUSSUPPORT_H
