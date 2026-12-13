#ifndef BONUSSUPPORT_H
#define BONUSSUPPORT_H

#include "gmglobals.h"
#include "objectlist.h"
#include "animmaster.h"
#include "secondaryfxmanager.h"
#include "skelmobile.h"
#include "gameprogress.h"
#include "camera.h"
#include "model.h"
#include "particlepool.h"
#include "name.h"
#include "light.h"
#include "soundmanager.h"
#include "posobject.h"
#include "objectfactory.h"
#include "racemanager.h"
#include "terrain.h"
#include "aisupervisor.h"

struct cOverlay;
struct sVec2;

// Declarations of not-yet-decompiled classes that the bonus-game units (cSandyBonusGame ...) call
// into. Names and signatures are guesses from the call sites. Placeholder bodies are in
// stubs_g14.cpp.

// Sound / animation loop object of a person (the pointer at +0x1e4).
typedef cAnimMaster cBonusLoops; // animmaster.h

// A character that is picked up and dropped off (name "pickup%i"), the kart's driver (cLegoNormalRacer
// 0x1f8) and the drop-off markers ("target%i", only their position / rotation is read): walking
// skeleton objects, cWalkerSkeleton (skelmobile.h; the concrete subclass is not known). bonusgame.h /
// bonuspeople.h declare the pointers through this name.
typedef cWalkerSkeleton cBonusPerson;

// Sound or speech playing object returned by FUN_0047f990.
class cEventList;
typedef cEventList cBonusSound; // (scripttrigger.h; g13's cutscene.h)

struct sBonusListener {
	char m_unk0x00[0x10]; // 0x00
	Vector m_unk0x10;      // 0x10
};

// FUN_0047e360 (unk5331f0.h) returns the marker singleton; its m_node (0x7c) is read as an sBonusListener.

// FUN_0047f990 (startlights.h, returns void*) returns a cBonusSound.

// Per-player slot of the structure at 0x53e3c0, 0x344 bytes.


// gpRaceData: sGameState (terrain.h; m_count, m_players, m_unk0x360).


#endif // BONUSSUPPORT_H
