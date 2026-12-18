#ifndef AICOMMON_H
#define AICOMMON_H

#include "gamemanager.h"

// Declarations shared by the AI units (0x4483b0 aisupervisor.cpp and 0x455ae0 carai.cpp).

class cLegoRacer;
class cAISupervisor;

// The race / battle mode objects are read directly: gTheGameManager.m_pRaceManager (racemanager.h)
// and m_pBattleManager (battlemanager.h); the old sAIMode view of them is gone (op167).

// The camera code tests the active cheats: gTheGameManager.m_pSecondaryManager->m_pCheatDetector->m_active
// (gameflow.h cSecondaryManager, cheatinput.h cLegoCheatDetector); the old sAIView view of it is gone (op170).

// The object at 0x5544b0 is cNetworkControl (gamenet.h; m_mode).

// 0x5544bc is cReverbAreaManager (reverb.h); 0x43dc40 returns its area at a point (0 = none).
class cReverbAreaManager;

// The track object at 0x5544b8 (0x4b55c0 tests whether a point is blocked).
class cAIWorld {
public:
	inline int TestPosition(struct Vector* p_pos); // 0x4b55c0 = cKillSphereSupervisor's (aitrack.h; defined in aisupervisor.h)
};


class cWeaponsManager;
// The weapons manager (Game Manager +0xac): the AI asks it which weapon a racer holds and sends it messages.
inline cWeaponsManager* FUN_inline_AIEvents() { return gTheGameManager.m_pWeaponsManager; }
#include "pickupmanager.h"


// The event names (0x576f50 ...) are eventnames.h's.

#endif // AICOMMON_H
