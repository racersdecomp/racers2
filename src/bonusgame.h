#ifndef BONUSGAME_H
#define BONUSGAME_H

#include "bonussupport.h"
#include "gamemanager.h"

#include "objectlist.h"
#include "unk554490.h"

class cGeneralMobile;
struct cOverlay;
class cTextString;
class cSoundVoice;

class cWalkerSkeleton; // skelmobile.h
typedef cWalkerSkeleton cBonusPerson; // (bonussupport.h)
// The object behind gTheGameManager.m_pNPCTextManager is cNPCTextManager (voiceplayer.h).

// Unit 0x4964d0 - 0x4982a0: the base class of the bonus games ("cBonusGame" is a guess; the name
// of its vtable 0x534574 is unknown) and its shared HUD, state machine and pickup handling. The
// derived games (0x495480 ..., 0x4985e0 ...) live in other units. The unit starts with the
// maths.h 2 pi initialiser (0x4964d0 / 0x4964e0).

// gTheGameManager.m_pNPCTextManager: cUnk0x554490 (unk554490.h).

// The racer the bonus games drive: cLegoNormalRacer (unk447190.h; PS2 cBonusGameManager::m_pRacer).
class cLegoNormalRacer;




// gTheGameManager.m_pHUDManager is the HUD manager cHUDManager (hud.h; m_positions at 0x64 is its cHUDPositions).


// gTheGameManager.m_pSecondaryManager: cSecondaryManager (cutscene.h). gTheGameManager.m_pStoryManager: cUnk0x554484 (startlights.h).
// gTheGameManager.m_pSecondaryEffectsManager: cSecondaryEffectsManager (its m_targetScore is the cEffectScreenFades). FUN_0047f990 returns the
// cEventList (cBonusSound, bonussupport.h).


// One record of the table behind gpGameData + 0x244: five ints and a time.
struct sBonusRecord {
	sPlayerName m_name; // 0x00 the player's name (sGameSettings::m_controls.m_names[0])
	float m_unk0x14;  // 0x14 best time
};

class cBonusPickup; // bonuspickup.h

// The HUD items the HUD hands to cBonusGameManager::SetUpHUD (PS2 sBonusGameHUDItems, passed by reference; built by
// cHUD::SetUpHUD 0x42f620). Members named after the manager members they are copied to.
// SIZE 0x20
struct sBonusGameHUDItems {
	cOverlay** m_ppCarriedOverlays; // 0x00
	cOverlay* m_pMapOverlay;        // 0x04
	cOverlay** m_ppPickupOverlays;  // 0x08
	cOverlay* m_pPlayerOverlay;     // 0x0c
	cOverlay* m_pTargetOverlay;     // 0x10
	cOverlay* m_pScoreOverlay;      // 0x14
	cTextString* m_pScoreString;    // 0x18
	int m_mapTexture;               // 0x1c
};

// UNSURE-NAME: states of cBonusGameManager::m_state, named after what the code does in each. The member stays int: PS2 cBonusGameManager::m_State is int.
enum eBonusGameState {
	tBonusStateIntro = 0,
	tBonusStatePressWhenReady = 1,
	tBonusStateActive = 2,
	tBonusStateEndPause = 3,
	tBonusStateOutro = 4,
	tBonusStateBonusAwardMenu = 5,
	tBonusStatePostAwardMenu = 6,
	tBonusStatePostRaceMenu = 7,
	tBonusStateQuit = 8
};

// Base of the bonus-game objects (vtable 0x534574, constructor 0x496700). The name is a guess.
// Derived classes: 0x495480 (cAdventurersBonusGame), 0x495680 (cArcticBonusGame), 0x4985e0 (cSandyBonusGame),
// 0x498420 and 0x4982c0. SIZE 0x15c.
// VTABLE: LEGORACERS2 0x534574
class cBonusGameManager : public cObject {
public:
	static cBonusGameManager* Build(int p_type); // 0x496760 (PS2 cBonusGameManager::Build)
	void Render() {}
	cBonusGameManager();          // 0x496700
	virtual ~cBonusGameManager(); // 0x496750 (body), 0x496730 (deleting)
	virtual void InitialiseObject();             // 0x496860
	virtual int UpdateObject(float p_time);    // VTable0x18: 0x496e70: state machine step
	virtual void ShutDownObject();             // 0x496e10
	// FUNCTION: LEGORACERS2 0x4954a0 FOLDED
	virtual int GetObjectSize() { return 0x15c; } // VTable0x50: (in the first derived unit)
	virtual void Begin(int p_flag);     // 0x496f00
	virtual void Restart();               // 0x497090
	virtual void QuitBonus(int p_a);        // 0x4971d0
	virtual void LoadTextures();               // 0x497f50
	virtual void FreeTextures();               // 0x498070
	virtual void ProcessPickup(void* p_pickup) = 0;
	virtual void DropAllPickups();               // 0x4975b0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void StaticCollision(int) {}          // VTable0x70: 0x403930
	// FUNCTION: LEGORACERS2 0x4954b0
	virtual float BonusGameGravity() { return cMobilePhysics::AccelDueToGravity; }
	virtual void DropPickup();               // 0x4974f0
	virtual int StateActive(float p_time);    // 0x4973c0
	virtual void InitCarriedHUDItems();               // 0x497c80
	virtual void UpdateMapHUDItems();               // 0x497d80
	virtual void UpdateCarriedHUDItems();               // 0x497ee0
	virtual void LoadPickups();               // 0x498120

	void CheckForNewRecordTime();
	int StateIntro(float p_time);
	int StatePressWhenReady(float p_time);
	int UpdateScoreHUDItems();
	void PrepareEndState(int p_a);
	int StateEndPause(float p_time);
	int StateOutro(float p_time);
	int StatePostAwardMenu(float p_time);
	void SetUpHUD(sBonusGameHUDItems& p_items);
	void InitMapHUDItems();
	void InitScoreHUDItems();
	void UpdateHUD();
	void FUN_00498100();
	void GetMapDotPosition(sVec2& p_out, const Vector& p_pos);

	// Members: PS2 DWARF names (ps2_types.md cBonusGameManager, size 0x15c; lint2).
	int m_targetScore;            // 0x58 pickups needed
	int m_bSuccess;               // 0x5c won
	int m_bBonusAwarded;          // 0x60
	float m_gameTimer;            // 0x64 time left
	float m_startTime;            // 0x68 time limit
	float m_dropTimer;            // 0x6c
	int m_maxCarriedItems;        // 0x70
	int m_score;                  // 0x74 collected
	int m_numCarriedItems;        // 0x78 remaining
	int m_difficulty;             // 0x7c
	int m_pickupIconOff;          // 0x80 texture
	int m_pickupIconOn;           // 0x84 texture
	Vector m_vTargetPos;          // 0x88 target position
	int m_bShowTarget;            // 0x94
	cGeneralMobile* m_pickups[16]; // 0x98 PS2 m_Pickups (cBonusPickup / cSandyBonusGame's cBonusPerson)
	int m_numPickups;             // 0xd8
	const char* m_pickupModel;    // 0xdc pickup model file name
	cLegoNormalRacer* m_pRacer;   // 0xe0
	cSoundVoice* m_pScoreSound;   // 0xe4 PS2 cSoundEffect*
	cSoundVoice* m_pGuardSound;   // 0xe8 PS2 cSoundEffect*
	cSoundVoice* m_pTimerSound;   // 0xec PS2 cSoundEffect*
	int m_timeGate;               // 0xf0
	cBonusSound* m_pScript;       // 0xf4 PS2 cEventList* (cBonusSound = cEventList)
	int m_state;                  // 0xf8
	float m_timer;                // 0xfc
	cTextString* m_pEndString;    // 0x100
	cOverlay** m_ppCarriedOverlays; // 0x104
	cOverlay* m_pMapOverlay;      // 0x108
	cOverlay** m_ppPickupOverlays; // 0x10c
	cOverlay* m_pPlayerOverlay;   // 0x110
	cOverlay* m_pTargetOverlay;   // 0x114
	cOverlay* m_pScoreOverlay;    // 0x118
	cTextString* m_pScoreString;  // 0x11c
	float m_scoreStringScale;     // 0x120
	int m_mapTexture;             // 0x124
	int m_bTexturesAreLoaded;     // 0x128
	sVec2 m_mapOrigin;            // 0x12c PS2 sPoint
	sVec2 m_mapSize;              // 0x134 PS2 sPoint
	float m_terrainMinx;          // 0x13c
	float m_terrainMinz;          // 0x140
	float m_invTerrainSizex;      // 0x144
	float m_invTerrainSizez;      // 0x148
	int m_playerTexture;          // 0x14c
	int m_pickupTexture;          // 0x150
	int m_targetTexture;          // 0x154
	int m_debounced;              // 0x158
	int GetPickupIndex(cGeneralMobile*); // PS2 (no PC body; return type assumed)
	void NotifyBonusHasBeenAwarded(); // PS2 (no PC body; return type assumed)
	void StatePostRaceMenu(float); // PS2 (no PC body; return type assumed)
};

// Slot 0x68 (0x4984f0, in the unit of cMarsBonusGame) is shared by several bonus games. The original
// source probably had a common class for it; the name is a guess.
class cBonusCollectGame : public cBonusGameManager {
public:
	virtual void ProcessPickup(void* p_pickup);
};

int GetNumberOfRacers(int p_index);

inline cLegoFontManager* FUN_inline_FontHolder() { return gTheGameManager.m_pFontManager; }
struct sGameSettings; // gamesettings.h
extern sGameSettings* gpGameData;
extern float TimeGateValues[]; // warning times (bonusgame.cpp)

#endif // BONUSGAME_H
