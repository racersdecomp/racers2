#ifndef AICOMMON_H
#define AICOMMON_H

#include "gamemanager.h"

// Declarations shared by the AI units (0x4483b0 aisupervisor.cpp and 0x455ae0 carai.cpp).

// The game state object that 0x53e3c0 points at. Only the used fields are named.
class cLegoRacer;
class cAISupervisor;

struct sAIGame {
	eGameType m_gameType;  // 0x00
	int m_adventureMode;  // 0x04
	eRaceType m_raceType;  // 0x08
	int m_worldID;  // 0x0c
	int m_trackID;  // 0x10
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
	cAISupervisor* m_unk0x68;               // 0x68
};

struct cRaceManager;
class cNetScreenA;
inline sAIMode* FUN_inline_AIMode() { return (sAIMode*) gTheGameManager.m_pRaceManager; }
inline sAIMode* FUN_inline_AIBattle() { return (sAIMode*) gTheGameManager.m_pBattleManager; } // the battle mode object (+0x58 is read)

// The view object at 0x554470: +0x17c points at a record whose +0x178 holds flags.
struct sAIViewRecord {
	char m_unk0x00[0x178];
	unsigned int m_unk0x178; // 0x178 flags
};
struct sAIView {
	char m_unk0x00[0x17c];
	sAIViewRecord* m_unk0x17c; // 0x17c
};
// cHudResources: gamemanager.h (cSecondaryManager).
inline sAIView* FUN_inline_AIView() { return (sAIView*) gTheGameManager.m_pSecondaryManager; }

// The object at 0x5544b0 is cNetworkControl (gamenet.h; m_mode).

// 0x5544bc is cReverbAreaManager (reverb.h); 0x43dc40 returns its area at a point (0 = none).
class cReverbAreaManager;

// The track object at 0x5544b8 (0x4b55c0 tests whether a point is blocked).
class cAIWorld {
public:
	inline int TestPosition(class Vector* p_pos); // 0x4b55c0 = cKillSphereSupervisor's (aitrack.h; defined in aisupervisor.h)
};


class cWeaponsManager;
// The weapons manager (Game Manager +0xac): the AI asks it which weapon a racer holds and sends it messages.
inline cWeaponsManager* FUN_inline_AIEvents() { return gTheGameManager.m_pWeaponsManager; }
#include "pickupmanager.h"


// The event names (0x576f50 ...) are eventnames.h's.

#endif // AICOMMON_H
