#ifndef AICOMMON_H
#define AICOMMON_H

#include "gamemanager.h"

// Declarations shared by the AI units (0x4483b0 aisupervisor.cpp and 0x455ae0 carai.cpp).

class cLegoRacer;
class cAISupervisor;

// The race / battle mode objects are read directly: gTheGameManager.m_pRaceManager (racemanager.h)
// and m_pBattleManager (battlemanager.h); the old sAIMode view of them is gone (op167).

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
