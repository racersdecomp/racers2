#ifndef AICOMMON_H
#define AICOMMON_H

#include "gmglobals.h"
#include "objectlist.h"
#include "eventnames.h"

// Declarations shared by the AI units (0x4483b0 aisupervisor.cpp and 0x455ae0 carai.cpp).

// An object the AI talks to (the driver's controller?): it has a state at +0x180 (7 and 4 are the
// values the AI code tests for). Virtual 0x3c takes a message name and its data. Names are guesses.
class cAIEntity {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(const String24* p_name, void* p_data);

	char m_unk0x04[0x180 - 4];
	int m_unk0x180; // 0x180
	int m_unk0x184; // 0x184
	char m_unk0x188[8];
	float m_unk0x190; // 0x190
};

// The object the global at 0x5544a4 points at (message hub, the events of the game). Slot 0x3c
// sends a message to every listener; 0x490130 finds the entity registered for a key.
class cAIEvents {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(const String24* p_name, void* p_data);

	cAIEntity* DoesRacerHaveAWeapon(void* p_key); // 0x490130 (bonuspickup.h cUnk0x5544a4): find the entity (by key) in the table at +0x19c
};

// The game state object that 0x53e3c0 points at. Only the used fields are named.
class cLegoRacer;
class cAIManager;

struct sAIGame {
	int m_unk0x00;  // 0x00
	int m_unk0x04;  // 0x04
	int m_unk0x08;  // 0x08
	int m_unk0x0c;  // 0x0c
	int m_unk0x10;  // 0x10
	char m_unk0x14[0x18 - 0x14];
	int m_unk0x18;           // 0x18 number of players
	char m_unk0x1c[0x20 - 0x1c];
	float m_unk0x20;         // 0x20 difficulty scale
	char m_unk0x24[0x28 - 0x24];
	cLegoRacer* m_unk0x28[4]; // 0x28 the players
};

// These objects are declared by their own units with their own types (terrain.h sGameState, startlights.h
// cRaceManager, gamenet.h cNetScreenA, unk554470.h cSecondaryManager, chatbox.h sUnk0x5544b0, bonuspickup.h
// cUnk0x5544a4): the AI code views them through these casts.
struct sGameState;
extern sGameState* gpRaceData;
inline sAIGame* FUN_inline_AIGame() { return (sAIGame*) gpRaceData; }

// The mode-4 object at 0x554474 (only some fields are used here).
struct sAIMode {
	char m_unk0x00[0x58];
	int m_unk0x58;            // 0x58
	char m_unk0x5c[8];
	class cCheckPointSupervisor* m_unk0x64; // 0x64
	cAIManager* m_unk0x68;                  // 0x68
};

struct cRaceManager;
class cNetScreenA;
inline sAIMode* FUN_inline_AIMode() { return (sAIMode*) g_unk0x554474; }
inline sAIMode* FUN_inline_AIBattle() { return (sAIMode*) g_unk0x554478; } // the battle mode object (+0x58 is read)

// The view object at 0x554470: +0x17c points at a record whose +0x178 holds flags.
struct sAIViewRecord {
	char m_unk0x00[0x178];
	unsigned int m_unk0x178; // 0x178 flags
};
struct sAIView {
	char m_unk0x00[0x17c];
	sAIViewRecord* m_unk0x17c; // 0x17c
};
// cHudResources: gmglobals.h (cSecondaryManager).
inline sAIView* FUN_inline_AIView() { return (sAIView*) g_unk0x554470; }

// The object at 0x5544b0 (+0x5c is a mode) and the one at 0x5544bc (tests a point).
struct sAIModeHolder {
	char m_unk0x00[0x5c];
	int m_unk0x5c; // 0x5c
};
struct sUnk0x5544b0;
inline sAIModeHolder* FUN_inline_AIModeHolder() { return (sAIModeHolder*) g_unk0x5544b0; }

// 0x5544bc is cReverbAreaManager (reverb.h); 0x43dc40 returns its area at a point (0 = none).
class cReverbAreaManager;

// The track object at 0x5544b8 (0x4b55c0 tests whether a point is blocked).
class cAIWorld {
public:
	inline int TestPosition(class Vector* p_pos); // 0x4b55c0 = cKillSphereSupervisor's (aitrack.h; defined in aisupervisor.h)
};

extern int g_unk0x572f94;

class cWeaponsManager;
inline cAIEvents* FUN_inline_AIEvents() { return (cAIEvents*) g_unk0x5544a4; }
#include "bonuspickup.h"
#include "pickupmanager.h"

inline cAIEntity* cAIEvents::DoesRacerHaveAWeapon(void* p_key)
{
	return (cAIEntity*) ((cWeaponsManager*) this)->DoesRacerHaveAWeapon((cObject*) p_key);
}

// The event names (0x576f50 ...) are eventnames.h's.

#endif // AICOMMON_H
