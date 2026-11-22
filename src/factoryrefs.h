#ifndef FACTORYREFS_H
#define FACTORYREFS_H

#include "secondaryfxmanager.h"
#include "gamemanager.h"

// The global object at 0x5543f8 is the Game Manager (cGameManager, gamemanager.h / gmglobals.h).

inline void cGameManager::FUN_00479030()
{
	((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::FUN_004aa790();
}

#endif // FACTORYREFS_H
