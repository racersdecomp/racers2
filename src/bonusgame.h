#ifndef BONUSGAME_H
#define BONUSGAME_H

#include "bonussupport.h"
#include "camera.h"
#include "controller.h"
#include "factoryrefs.h"
#include "generalmobile.h"
#include "hullmodel.h"
#include "overlay.h"
#include "gmglobals.h"
#include "gamemanager.h" // sPlayerName, sGameSettings (the record table)

#include "objectlist.h"
#include "soundmanager.h"
#include "unk554490.h"
#include "window.h" // FUN_004b4a60 / GetForceFeedbackDevice (command-line switches)

class cWalkerSkeleton; // skelmobile.h
typedef cWalkerSkeleton cBonusPerson; // (bonussupport.h)
#include "weapon.h"
// The object behind g_unk0x554490 is cNPCTextManager (voiceplayer.h).

// Unit 0x4964d0 - 0x4982a0: the base class of the bonus games ("cBonusGame" is a guess; the name
// of its vtable 0x534574 is unknown) and its shared HUD, state machine and pickup handling. The
// derived games (0x495480 ..., 0x4985e0 ...) live in other units. The unit starts with the
// maths.h 2 pi initialiser (0x4964d0 / 0x4964e0).

// g_unk0x554490: cUnk0x554490 (unk554490.h).

// The kart / player object the bonus games drive: cBonusKart (bonussupport.h).
typedef cBonusKart cUnk0xe0;
inline unsigned char* cBonusKart::GetControlData(int p_a) { return (unsigned char*) ((cWeaponOwner*) this)->GetControlData(p_a); } // the kart (weapon.h)

extern float g_unk0x5790cc;

// Config table of the game manager (g_unk0x554480 + 0x64): one entry per id, each a few floats.
class cBonusConfig {
public:
	inline int* GetHUDPosition(int p_id); // = cHUDPositions (hud.h; inline in bonusgame.cpp)
};

class cCutsceneTarget; // cutscene.h

// g_unk0x554480 is the HUD manager cHUDManager (hud.h; its m_positions at 0x64 is cBonusConfig here).

// g_unk0x554470: cUnk0x554470 (cutscene.h). g_unk0x554484: cUnk0x554484 (startlights.h).
// g_unk0x5544a0: cSecondaryEffectsManager (its m_unk0x58 is the cEffectScreenFades). FUN_0047f990 returns the
// cEventList (cBonusSound, bonussupport.h).

struct sUnk0x5544c4 {
	char m_unk0x00[0x0c]; // 0x00
	cFont* m_unk0x0c;     // 0x0c
};

// One record of the table behind gpGameData + 0x244: five ints and a time.
struct sBonusRecord {
	sPlayerName m_name; // 0x00 the player's name (sGameSettings::m_controls.m_names[0])
	float m_unk0x14;  // 0x14 best time
};

class cBonusPickup; // bonuspickup.h

// Hud sprite / text setup struct passed to cBonusGameManager::SetUpHUD by the derived games.
struct sBonusHudSetup {
	cOverlay** m_unk0x00; // 0x00 -> 0x104
	cOverlay* m_unk0x04;  // 0x04 -> 0x108
	cOverlay** m_unk0x08; // 0x08 -> 0x10c
	cOverlay* m_unk0x0c;  // 0x0c -> 0x110
	cOverlay* m_unk0x10;  // 0x10 -> 0x114
	cOverlay* m_unk0x14;  // 0x14 -> 0x118
	cTextString* m_unk0x18;    // 0x18 -> 0x11c
	int m_unk0x1c;              // 0x1c -> 0x124
};

// Base of the bonus-game objects (vtable 0x534574, constructor 0x496700). The name is a guess.
// Derived classes: 0x495480 (cAdventurersBonusGame), 0x495680 (cArcticBonusGame), 0x4985e0 (cSandyBonusGame),
// 0x498420 and 0x4982c0. SIZE 0x15c.
// VTABLE: LEGORACERS2 0x534574
class cBonusGameManager : public cObject {
public:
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
	virtual void ProcessPickup(cBonusPickup* p_pickup) = 0;
	virtual void DropAllPickups();               // 0x4975b0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x70(int) {}          // 0x403930
	// FUNCTION: LEGORACERS2 0x4954b0
	virtual float BonusGameGravity() { return g_unk0x5790cc; }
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
	void SetUpHUD(sBonusHudSetup* p_setup);
	void InitMapHUDItems();
	void InitScoreHUDItems();
	void FUN_00497d20();
	void FUN_00498100();
	void GetMapDotPosition(sVec2* p_out, Vector* p_pos);

	int m_unk0x58;                  // 0x58: pickups needed
	int m_unk0x5c;                  // 0x5c: won
	int m_unk0x60;                  // 0x60
	float m_unk0x64;                // 0x64: time left
	float m_unk0x68;                // 0x68: time limit
	float m_unk0x6c;                // 0x6c
	int m_unk0x70;                  // 0x70
	int m_unk0x74;                  // 0x74: collected
	int m_unk0x78;                  // 0x78: remaining
	int m_unk0x7c;                  // 0x7c
	int m_unk0x80;                  // 0x80: texture
	int m_unk0x84;                  // 0x84: texture
	Vector m_unk0x88;                // 0x88: target position
	int m_unk0x94;                  // 0x94
	union {
		cBonusPickup* m_unk0x98[16]; // 0x98
		cBonusPerson* m_people[16];  // 0x98 (cSandyBonusGame: the people to collect)
	};
	int m_unk0xd8;                  // 0xd8: number of pickups
	const char* m_unk0xdc;          // 0xdc: pickup model file name
	cBonusKart* m_unk0xe0;          // 0xe0
	cSoundVoice* m_unk0xe4;         // 0xe4
	cSoundVoice* m_unk0xe8;         // 0xe8
	cSoundVoice* m_unk0xec;         // 0xec
	int m_unk0xf0;                  // 0xf0
	cBonusSound* m_unk0xf4;         // 0xf4
	int m_unk0xf8;                  // 0xf8: state
	float m_unk0xfc;                // 0xfc
	cTextString* m_unk0x100;       // 0x100
	cOverlay** m_unk0x104;    // 0x104
	cOverlay* m_unk0x108;     // 0x108
	cOverlay** m_unk0x10c;    // 0x10c
	cOverlay* m_unk0x110;     // 0x110
	cOverlay* m_unk0x114;     // 0x114
	cOverlay* m_unk0x118;     // 0x118
	cTextString* m_unk0x11c;       // 0x11c
	float m_unk0x120;               // 0x120
	int m_unk0x124;                 // 0x124
	int m_unk0x128;                 // 0x128
	float m_unk0x12c;               // 0x12c
	float m_unk0x130;               // 0x130
	float m_unk0x134;               // 0x134
	float m_unk0x138;               // 0x138
	float m_unk0x13c;               // 0x13c
	float m_unk0x140;               // 0x140
	float m_unk0x144;               // 0x144
	float m_unk0x148;               // 0x148
	int m_unk0x14c;                 // 0x14c
	int m_unk0x150;                 // 0x150
	int m_unk0x154;                 // 0x154
	int m_unk0x158;                 // 0x158
};

// Slot 0x68 (0x4984f0, in the unit of cMarsBonusGame) is shared by several bonus games. The original
// source probably had a common class for it; the name is a guess.
class cBonusCollectGame : public cBonusGameManager {
public:
	virtual void ProcessPickup(cBonusPickup* p_pickup);
};

cBonusGameManager* FUN_00496760(int p_type);
int FUN_00498270(int p_index);

struct sHudFontHolder; // gameview.h
inline sUnk0x5544c4* FUN_inline_FontHolder() { return (sUnk0x5544c4*) g_unk0x5544c4; }
struct sGameSettings; // gamesettings.h
extern sGameSettings* gpGameData;
extern float g_unk0x54934c[]; // warning times (bonusgame.cpp)

#endif // BONUSGAME_H
