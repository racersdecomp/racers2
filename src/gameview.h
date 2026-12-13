#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include "gmglobals.h"

#include "objectlist.h"
#include "overlay.h"
#include "profile.h"
#include "terrain.h"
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
#include "hudwidget.h"
#include "reverb.h"
#include "chatbox.h"
#include "bonusgame.h"
#include "foyerhotspot.h"

// Provisional views of the engine and game objects that the game-mode units (0x4069c0 -
// 0x40b8c0) use. Every class here is a typed window on an object that is decompiled elsewhere
// (or not at all yet); when the real declaration is integrated, replace the include and drop the
// view. The global at 0x554450 selects the current game mode; 0x554470 - 0x5544c4 are pointers
// to the objects of the individual modes (names are guesses).

// ---------------------------------------------------------------------------
// 2D overlay (the real declarations are overlay.h's in the integrated tree)
// ---------------------------------------------------------------------------

// sHudVec2: hudwidget.h.

// 4-byte colour.
struct sHudColor {
	sHudColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

typedef cFont sHudFont;

// The sprite and text handles and the overlay manager are overlay.h's cOverlay, cTextString
// and g_overlayManager (0x655228); sOverlayProps / sTextStringProps are views of sOverlayProps /
// sTextStringProps with the constructor shapes these units need (cast when passing them).

// ---------------------------------------------------------------------------
// Game objects
// ---------------------------------------------------------------------------

// The font holder at 0x5544c4 is cLegoFontManager (fontset.h).

// sInt4 and sGamePlayerSlot (the player slots of the game data): terrain.h.
// The game data at 0x53e3c0 (players at 0x28, the eight sGamePlayerSlot at 0x4c): terrain.h sGameState.
// One entry of the idle demo table at 0x53e390 (five entries).
struct sIdleDemo {
	int m_unk0x00; // 0x00 goes to sGameData::m_unk0x0c
	int m_unk0x04; // 0x04 goes to sGameData::m_unk0x10
};

extern sIdleDemo Demos[];

// The game objects at 0x554470 and 0x5544a8 (only the members used here).
// The object at 0x554470 (state, timer, options): cHudResources (hudwidget.h).

// The Menu Manager at 0x5544a8 is frontend.h cMenuManager (gmglobals.h).

// The mode-4 object at 0x554474: cRaceManager (startlights.h).

// The players (sGameState::m_players, PS2 sRaceData::pRacer) are aisupervisor.h cLegoRacer.

// The mode objects at 0x55447c, 0x5544a0, 0x5544b0, 0x5544b4 and 0x5544bc (only the members used
// here); 0x554478 is battlemanager.h cBattleManager (typedef cUnk0x554478 in gmglobals.h).

// cFoyerManager (0x55447c, state at 0x58): foyerhotspot.h.

// 0x5544a0 is cSecondaryEffectsManager; this view types its 0x58 as an int*.
struct sUnk0x5544a0View {
	char m_unk0x00[0x58];
	int* m_unk0x58; // 0x58
};

// The object at 0x5544b4 is cBonusGameManager (bonusgame.h).

// The object at 0x5544b0 is cNetworkControl (gamenet.h).

// The object at 0x5544bc is cReverbAreaManager (reverb.h).


#endif // GAMEVIEW_H
