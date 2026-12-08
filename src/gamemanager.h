#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include "controller.h"
#include "objectlist.h"
#include "specialglyphs.h"
#include "gmglobals.h"
#include "carbuilderentry.h"
#include "inputstate.h"
#include "brickcreation.h"

// Parts of the "Game Manager" object (g_unk0x5543f8, a cObject built at 0x406fa0 in the unit
// before this one) and of the structures it contains that the unit at 0x40a870 - 0x40b3e0
// implements. None of the names are known; this header only holds what these functions touch.

// A name of up to eight wide characters ("--------" when empty; the default player names are
// "1UP" and "2UP").
// SIZE 0x14
struct sPlayerName {
	sPlayerName* FUN_0040aef0();                    // fill with eight '-'
	sPlayerName* FUN_0040af10(const char* p_name);  // widen p_name into this
	sPlayerName* FUN_0040af30(const wchar_t* p_name);

	wchar_t m_chars[10]; // 0x00
};

// A wide name followed by a value; the Game Manager has 25 of them at 0x374.
// SIZE 0x18
struct sWideSlot {
	// FUNCTION: LEGORACERS2 0x4071a0
	sWideSlot()
	{
		m_name.FUN_0040aef0();
		m_unk0x14 = -1.0f;
	}

	sPlayerName m_name; // 0x00
	float m_unk0x14;  // 0x14 (g46: -1.0f in the constructor)
};

// The player setup at 0x130: a float and the two player names.
// SIZE 0x2c
struct sControlSetup {
	void SetPlayerName(const sPlayerName* p_name, int p_index); // store a player name

	sControlSetup()
	{
		for (int i = 0; i < 2; i++) {
			m_names[i].FUN_0040aef0();
		}
	}

	float m_unk0x00;        // 0x00
	sPlayerName m_names[2];   // 0x04
};

// The thing a controller configuration is applied to (the vtable-less object at 0x4b7da0).
struct sInputEvent {
	void FUN_inline_Init(int p_mode, int p_value)
	{
		m_unk0x0c = 0;
		m_unk0x08 = p_mode;
		if (p_mode == 1) {
			m_unk0x0c = 0;
		}
		else if (p_mode == 3) {
			m_unk0x0c = p_value;
		}
	}

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
	int m_unk0x10; // 0x10
	int m_unk0x14; // 0x14
};

class cControlSink {
public:
	// A view of cController (controller.h); sInputEvent is its sControllerBinding.
	void AddNewMapping(sInputEvent* p_event)
	{
		((cController*) this)->AddNewMapping((const sControllerBinding*) p_event);
	}

	char m_unk0x00[0x14];
	int m_unk0x14; // 0x14
};

// One player's controller configuration, 0xac bytes; the Game Manager has two at 0x1e4.
// SIZE 0xac
struct sControllerConfig {
	sControllerConfig(); // 0x4071f0
	void MapController(cControlSink* p_sink); // send the configuration to the sink

	int m_unk0x00;           // 0x00
	eDeviceType m_mode;      // 0x04 chosen device: keyboard or joystick
	int m_unk0x08;           // 0x08
	int m_unk0x0c[2][2];     // 0x0c two pairs { kind, value }
	int m_unk0x1c[9][2];     // 0x1c nine pairs, used when m_mode is tKeyboard
	int m_unk0x64[9][2];     // 0x64 nine pairs, used otherwise
};

// One 0x18 byte entry of the table that gpRaceData->m_unk0x0c points to.
// SIZE 0x18
struct sTableEntry {
	int m_unk0x00[6];
};

// A table of sTableEntry: a first block indexed [a * 5 + b - 1] (b from 1 to 5) and, from
// entry 50 on, a second block indexed [50 + a * 2 + b]. The table object itself starts with
// the entries (the -1 puts entry 0 at the object's address).
class cBestTimes {
public:
	void SetBestLapTime(int p_a, int p_b, const sTableEntry* p_entry);
	void SetBestRaceTime(int p_a, int p_b, const sTableEntry* p_entry);
	void SetBestBonusTime(int p_a, int p_b, const sTableEntry* p_entry); // PS2 Game Data.cpp; no PC caller found
	sTableEntry* GetBestLapTime(int p_a, int p_b);
	sTableEntry* GetBestBonusTime(int p_a, int p_b);
};

// Set of unlocked things, 0x20 bytes, at 0x350 of the Game Manager: two bit masks and a list of
// up to five ids.
// SIZE 0x20
struct cTrackLockData {
	int IsWorldUnlocked(int p_world) const; // PS2 name (no PC body; return type not attested)
	void LockAll(); // PS2 name (no PC body; return type not attested)
	void UnlockAll(); // PS2 name (no PC body; return type not attested)
	cTrackLockData() { FUN_0040b000(); }
	void FUN_0040b000(); // reset
	void UnlockAllBonuses();
	int GetWorldUnlockOrder(int p_id);          // index of p_id in the list, or -1
	void UnlockWorld(unsigned int p_id);
	void UnlockTrack(int p_a, int p_b);
	int IsTrackUnlocked(int p_a, int p_b);
	void FUN_0040b120(unsigned int p_bit);
	int HasWorldBeenVisited(unsigned int p_bit);
	void UnlockBonus(int p_a, int p_b, int p_c);
	int IsBonusUnlocked(int p_a, int p_b);
	int GetBonusUnlockOrder(int p_a);
	void SetBonusCompleted(int p_a, int p_b);
	int IsBonusCompleted(int p_a, int p_b);
	void Merge(const cTrackLockData* p_other); // merge
	void FUN_0040b2c0(int p_a, int p_b);
	// 0x42b200 is cSecondaryControls::IsControllerActive (inputstate.cpp): the same bit test on the first field.
	int IsControllerActive(int p_a) { return ((cSecondaryControls*) this)->IsControllerActive(p_a); }

	unsigned int m_unk0x00; // 0x00
	unsigned int m_unk0x04; // 0x04
	int m_ids[5];           // 0x08 -1 terminated
	unsigned int m_unk0x1c; // 0x1c
};

// Five slot numbers (reset to 0 - 4), 0x1c bytes.
// SIZE 0x1c
struct sSlotOrder {
	void FUN_0040b020();

	int m_unk0x00;     // 0x00
	int m_unk0x04;     // 0x04
	int m_order[5];    // 0x08
};

// A set of flags of two things (ids 0x0f and 0x25).
// SIZE 0x04
struct cCarLockData {
	cCarLockData() { LockAll(); }
	void LockAll(); // reset
	void UnlockAll();
	void UnlockCar(int p_id);
	int IsCarUnlocked(int p_id);
	void Merge(const unsigned int* p_other);

	unsigned int m_flags; // 0x00
};


// The 40 garage cars at 0xa7c (PS2 sGameData::GarageCars, sBrickCreationWrapper[40]).
typedef sBrickCreationWrapper sGmSlot;

// Four ints cleared by an inline constructor (one in each sGmView at 0x324, two at 0x809c).
// SIZE 0x10
struct sGmInt4 {
	sGmInt4()
	{
		m_unk0x00 = 0;
		m_unk0x04 = 0;
		m_unk0x08 = 0;
		m_unk0x0c = 0;
	}

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
};

// Eight records of 0x344 bytes at 0x8138 (the player slots of sGameState, terrain.h): PS2
// sRaceData::RacerData, sInitRacerData[8] (ps2_types: same layout).
// SIZE 0x344
struct sGmView {
	int m_unk0x00[8];                // 0x00 RacerID .. ForceFeedback
	sBrickCreationWrapper m_bricks;  // 0x20
	Vector m_seatPos;                // 0x314
	void* m_wheelData;               // 0x320
	sGmInt4 m_unk0x324;              // 0x324 Character (sCharacterInfo)
	int m_male;                      // 0x334
	float m_wheelUpgrade;            // 0x338
	float m_shieldUpgrade;           // 0x33c
	float m_engineUpgrade;           // 0x340
};

// Pointer members typed with the names of branch w/g46's gamemgr.h (the superset of this header,
// to be merged into it): forward declarations only.
class cPauseDetector;
class cLegoPauseController;
class cEffectsManager;
class cSecondaryEffectsManager;
class cDemoManager;
class cLocalisationStringsManager;
struct cRaceManager;
typedef cRaceManager cGmObj0x7c; // the Race Manager (racemanager.h)
class cBattleManager;
class cFoyerManager;
class cWeaponsManager;
class cStoryManager;
class sUnk0x554488;
class cTextBoxManager; typedef cTextBoxManager cUnk0x55448c; // textbox.h
class cNPCTextManager;
class cGmObj0x9c;
class cMenuManager;
class cGmObj0xb4;
class cNetworkControl; // gamenet.h
class cGmObj0xbc;
class cGmObj0xc8;
class cGmObj0xcc;
class cLoadingScreensManager;
class cCredits;
class cLegoWorld;
class cGmCar;
struct sGmPlayerRec;
class cScreenPrint;
class cCamera;
// cHudResources (0x78): gmglobals.h typedef of cSecondaryManager.
class cUnk0x496120;
class cGmPlayerObj;
struct sViewport;

// The best times at 0x374 (PS2 cBestTimes: BestLapTimes, BestRaceTimes, BestBonusTimes, sBestTime[25]
// each). Its implicit constructor builds the arrays: the first inline (the element ctor expanded in a
// loop), the other two through the vector constructor iterator (inline budget, vc6_inlining.md p6/p8).
// SIZE 0x708
struct sWideSlots {
	sWideSlot m_unk0x000[25]; // 0x000
	sWideSlot m_unk0x258[25]; // 0x258
	sWideSlot m_unk0x4b0[25]; // 0x4b0
};

// The Game Manager object (0x5543f8, gmglobals.h): a cObject (name "Game Manager", built from its
// own description at 0x5542c0 by 0x406f40). Several units read its sub-object pointers 0x78 - 0xd4
// as globals 0x554470 - 0x5544cc (gmglobals.h); 0x53e3bc / 0x53e3c0 point at +0x130 / +0x80ec.
// Unit 0x406dd0 - 0x40a870 (gamemgr.cpp) and 0x40a870 - 0x40b3e0 (gamemanager.cpp).
// A PC-only cGameManager member of unknown type (0x9b60 tail, see there). match-only placeholder: any
// type with an empty inline constructor gives the constructor its inline call site; a 0x14-byte one is
// borrowed because a new struct definition shifts the symbol numbering of every unit that includes this
// header (G10: 0x4297d0 / 0x4360d0 moved).
typedef sBrickCreationInfo sGmPcExtra;

// SIZE 0x9be0
// VTABLE: LEGORACERS2 0x52f528
class cGameManager : public cObject {
public:
	cGameManager(sObjectDescHeader* p_desc); // 0x406fa0
	virtual ~cGameManager();                 // 0x4071d0 (deleting), 0x407240
	virtual void InitialiseObject();             // slot 4: 0x407250
	virtual int UpdateObject(float p_time);    // VTable0x18: slot 6: 0x4082a0
	virtual void ShutDownObject();             // slot 7: 0x407f40
	// FUNCTION: LEGORACERS2 0x4071c0
	virtual int GetObjectSize() { return 0x9be0; } // slot 20

	cUnk0x496120* FUN_00496120(); // 0x496120: returns m_unk0xa4 (bonuspickup.h)

	// Empty: 0x479030, the shared bare ret the original link folded many empty functions into.
	// It is annotated as cSecondaryEffectsManager::Render, so call that copy.
	void FUN_00479030();

	void InitialiseGameData();  // reset the whole manager
	void InitialiseRaceData();  // reset the race state
	void InitialiseInitRaceData();  // set up the eight default players in the data at 0x53e3c0 (ignores this)
	void RegisterMaterialAnimators();  // register the animated material callbacks (materialfx.cpp; ignores this)
	void UnregisterMaterialAnimators();  // unregister them
	int FUN_0040a6d0();   // ask for the save path (ignores this)
	void ReinitialiseObjectsAndManagers();
	void DestroyCameras();
	void SetCamerasActive();
	void AssignController(cGmPlayerObj* p_obj);
	void UnassignController(cGmPlayerObj* p_obj);
	void SetHumanInputRecorded(cGmPlayerObj* p_obj, int p_value);
	void LoadEverPresentThings(int p_a);
	void DestroyEverPresentThings(int p_a);
	void FixUpFonts();
	void CachePlayerExpressions(int p_a);
	void SetDefaultPlayerNames();
	void ResetInGameManagers();
	void DestroyInGameManagers();
	void LoadWorld();
	void DestroyWorld();
	char* GetWorldName(int p_level);
	void SetDefaultControllerMappings(sControllerConfig* p_config, eDeviceType p_mode, int p_index);
	void PlayMusic(int p_a, int p_b);
	void PlayBootVideos();
	int FUN_0040a540(int p_set, int* p_language);
	int GetLR2DirectoryPath(char** p_path, int p_cd);
	void FUN_0040a760();
	void FUN_0040a7d0(char* p_path, int p_create);
	void LoadFoyer();
	void LoadTrack();
	void CreateInGameManagers(float p_a, float p_b);
	void FUN_004092d0();
	void CreateCamera(int p_index, const sViewport& p_viewport, int p_a, int p_flag);
	void ResetCameraViewports();
	void DestroyFoyer();
	void StopMusic(); // does not use this
	void DestroyTrack();
	// Unit 0x45e930 (not decompiled; the car / AI code calls them on the manager).
	void RemoveFromShieldAnimator(class cRenderObject* p_model);
	void AddToTankTrackAnimator(int p_a, class cMobilePhysics* p_b, int p_c);
	void RemoveFromTankTrackAnimator(int p_a);
	void SetShieldAnimator(class cRenderObject* p_model, float p_a);
	void AddToShieldAnimator(class cRenderObject* p_model, int p_a);

	int m_unk0x58;               // 0x58
	int m_unk0x5c;               // 0x5c
	int m_unk0x60;               // 0x60
	int m_unk0x64;               // 0x64
	int m_unk0x68;               // 0x68
	cPauseDetector* m_unk0x6c;   // 0x6c
	cLegoPauseController* m_unk0x70;     // 0x70
	cLocalisationStringsManager* m_unk0x74;    // 0x74
	cHudResources* m_unk0x78;    // 0x78 (0x554470)
	cGmObj0x7c* m_unk0x7c;       // 0x7c
	cBattleManager* m_unk0x80;       // 0x80
	cFoyerManager* m_unk0x84;       // 0x84
	cObject* m_unk0x88;          // 0x88
	cStoryManager* m_unk0x8c;       // 0x8c
	sUnk0x554488* m_unk0x90;     // 0x90
	cUnk0x55448c* m_unk0x94;       // 0x94
	cNPCTextManager* m_unk0x98;       // 0x98
	cGmObj0x9c* m_unk0x9c;       // 0x9c
	cObject* m_unk0xa0;          // 0xa0
	cEffectsManager* m_unk0xa4;  // 0xa4
	cSecondaryEffectsManager* m_unk0xa8; // 0xa8
	cWeaponsManager* m_unk0xac;   // 0xac
	cMenuManager* m_unk0xb0;        // 0xb0 "Menu Manager" (frontend.h)
	cGmObj0xb4* m_unk0xb4;       // 0xb4
	cNetworkControl* m_unk0xb8;  // 0xb8 PS2 pNetControl
	cGmObj0xbc* m_unk0xbc;       // 0xbc
	cObject* m_unk0xc0;          // 0xc0
	cObject* m_unk0xc4;          // 0xc4
	cDemoManager* m_unk0xc8;     // 0xc8
	cGmObj0xcc* m_unk0xcc;       // 0xcc
	cObject* m_unk0xd0;                // 0xd0
	cLoadingScreensManager* m_unk0xd4;   // 0xd4
	cCredits* m_unk0xd8;      // 0xd8
	cLegoWorld* m_unk0xdc;         // 0xdc
	int m_unk0xe0;               // 0xe0
	cCamera* m_unk0xe4[3];       // 0xe4
	cGmCar* m_unk0xf0[8];        // 0xf0
	sGmPlayerRec* m_unk0x110[8]; // 0x110
	sControlSetup m_unk0x130;               // 0x130
	int m_unk0x15c[25];                     // 0x15c
	int m_unk0x1c0;                         // 0x1c0
	int m_unk0x1c4;                         // 0x1c4
	float m_unk0x1c8;                       // 0x1c8
	float m_unk0x1cc;                       // 0x1cc
	int m_unk0x1d0;                         // 0x1d0
	int m_unk0x1d4;                         // 0x1d4
	int m_unk0x1d8;                         // 0x1d8
	int m_unk0x1dc;                         // 0x1dc
	int m_unk0x1e0;                         // 0x1e0
	sControllerConfig m_unk0x1e4[2];        // 0x1e4
	int m_unk0x33c;                         // 0x33c
	int m_unk0x340;                         // 0x340
	int m_unk0x344;                         // 0x344
	int m_unk0x348;                         // 0x348
	int m_unk0x34c;                         // 0x34c
	cTrackLockData m_unk0x350;                  // 0x350
	cCarLockData m_unk0x370;                 // 0x370
	sWideSlots m_unk0x374;                  // 0x374
	sGmSlot m_unk0xa7c[0x28];               // 0xa7c
	sGmInt4 m_unk0x809c[2];                 // 0x809c
	int m_unk0x80bc[2];                     // 0x80bc
	int m_unk0x80c4[2];                     // 0x80c4
	int m_unk0x80cc;                        // 0x80cc
	enum { c_flagCount0x80d0 = 5 };
	int m_unk0x80d0[c_flagCount0x80d0];     // 0x80d0 flags, all set to 1 by InitialiseGameData (one loop)
	unsigned int m_unk0x80e4;               // 0x80e4
	char m_unk0x80e8[0x4];
	int m_unk0x80ec;                        // 0x80ec
	char m_unk0x80f0[0x4];
	int m_unk0x80f4;                        // 0x80f4
	int m_unk0x80f8;                        // 0x80f8
	int m_unk0x80fc;                        // 0x80fc
	int m_unk0x8100;                        // 0x8100
	int m_unk0x8104;                        // 0x8104
	int m_unk0x8108;                        // 0x8108
	float m_unk0x810c;                      // 0x810c
	int m_unk0x8110;                        // 0x8110
	int m_unk0x8114[8];                     // 0x8114
	int m_unk0x8134;                        // 0x8134
	sGmView m_unk0x8138[8];                 // 0x8138
	int m_unk0x9b58;                        // 0x9b58
	int m_unk0x9b5c;                        // 0x9b5c
	// 0x9b60 - 0x9bdc: PC-only (the PS2 cGameManager is 0x9bc8 and ends with the race data), never read or
	// written by any PC code. match-only (layout hypothesis, arc2): five members whose types have empty
	// inline constructors. Their constructor calls are the five later inline sites of 0x406fa0 (vc6_inlining
	// p10: a member/local whose type has `T() {}` is a site) that lower the nested share of the earlier
	// member constructors: best-time tables 2 and 3 go through the vector constructor iterator, the first
	// stays an inline loop (4 members: 48.7%, 6: 93.2%, 5: 100%). Real types and sizes unknown.
	// Five separate members, not an array (an array is one vector-constructor-iterator site: 40.2%).
	sGmPcExtra m_unk0x9b60;                 // 0x9b60
	sGmPcExtra m_unk0x9b74;                 // 0x9b74
	sGmPcExtra m_unk0x9b88;                 // 0x9b88
	sGmPcExtra m_unk0x9b9c;                 // 0x9b9c
	sGmPcExtra m_unk0x9bb0;                 // 0x9bb0
	char m_unk0x9bc4[0x9bdc - 0x9bc4];
	cScreenPrint* m_unk0x9bdc;              // 0x9bdc
};

// The settings part of the Game Manager (+0x130; the initialised pointer at 0x53e3bc, gamemgr.cpp).
// Offsets here are relative to +0x130 (0x98 = manager 0x1c8, 0x220 = manager 0x350).
struct sGameSettings {
	sControlSetup m_controls; // 0x00 (manager 0x130; m_names: menuunk530498.cpp)
	char m_unk0x2c[0x98 - 0x2c];
	float m_musicVolume;      // 0x98
	float m_unk0x9c;          // 0x9c (effects volume; frontend.cpp)
	int m_unk0xa0;            // 0xa0
	int m_unk0xa4;            // 0xa4
	int m_unk0xa8[2];         // 0xa8 (per player)
	int m_language;           // 0xb0
	char m_unk0xb4[0x20c - 0xb4];
	int m_unk0x20c;           // 0x20c display mode (width, height, depth; frontend.cpp)
	int m_unk0x210;           // 0x210
	int m_unk0x214;           // 0x214
	int m_unk0x218;           // 0x218
	int m_unk0x21c;           // 0x21c
	cTrackLockData m_unlocks;     // 0x220 (manager 0x350; w/g11 called it the input manager)
	cCarLockData m_trackFlags; // 0x240 (manager 0x370)
	char m_unk0x244[0x94c - 0x244]; // 0x244 (manager 0x374) the record table, see FUN_inline_Records (PS2 BestTimes)
	sBrickCreationWrapper m_garageCars[40]; // 0x94c PS2 GarageCars: 8 saved cars per world
	char m_unk0x7f6c[0x7f8c - 0x7f6c]; // 0x7f6c (PS2 StoredCharacters)
	int m_unk0x7f8c[2];       // 0x7f8c (per player; frontend.cpp)
	int m_unk0x7f94[2];       // 0x7f94
	int m_unk0x7f9c;          // 0x7f9c
	int m_unk0x7fa0[7];       // 0x7fa0 (the block ends at 0x7fbc = manager 0x80ec, where sGameState starts)

	// The table of 0x18-byte records at 0x244 (best times; hud.cpp, frontend.cpp).
	cBestTimes* FUN_inline_Records() { return (cBestTimes*) m_unk0x244; }
};

extern sGameSettings* gpGameData;

// A view of the glyph / name table g_unk0x679b74 (cSpecialCharManager, specialglyphs.h) as far as the player
// names use it.
class cUnk0x679b74Names {
public:
	void SetPlayerName(const sPlayerName* p_name, int p_index)
	{
		((cSpecialCharManager*) this)->SetPlayerName((const wchar_t*) p_name, p_index);
	}
};

extern int g_unk0x53ee64[26];
#define g_unk0x53ee68 (g_unk0x53ee64 + 1) // 0x53ee68: the table at 0x53ee64 from its second entry;      // default values of the table at 0x15c
extern const char* g_unk0x53ed7c[46];    // car file names (the first eight: the default players)
extern sCarBuilderEntry ChassisTable[41];  // wheel placement table (carbuilderscreen.cpp); the address is stored in a player slot
void FUN_00403380(const char* p_name, void* p_buf); // carbuilder.cpp (reads 0x2f4 bytes)
inline void FUN_00403380(const sFileName& p_src, sFileName* p_dst) { FUN_00403380((const char*) &p_src, (void*) p_dst); }




#endif // GAMEMANAGER_H
