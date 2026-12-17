#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include "controller.h"
#include "specialglyphs.h"

#include "objectlist.h"
#include "carbuilderentry.h"
#include "inputstate.h"
#include "brickcreation.h"
#include "characterinfo.h"
#include "objflags.h"
#include "renderer.h" // eVideoRAMScheme

// The Game Manager (0x5543f8, size 0x9be0). The original has no separate variables inside it: what reads as a
// global at 0x554450 - 0x55dfd4 is a member of gTheGameManager (same code: mov reg, [abs]). Never put a
// // GLOBAL: annotation on an address inside 0x5543f8 - 0x55dfd8.
// PS2 eGameStateType: what the Game Manager is doing (its member at +0x58).
enum eGameStateType {
	tGSSecondaries = 0,
	tGSLoadWorld = 1,
	tGSDestroyWorld = 2,
	tGSFoyer = 3,
	tGSRace = 4,
	tGSBattle = 5,
	tGSBonus = 6
};

// PS2 enums of the race set-up (sRaceData) and the saved game (sGameData).
enum eGameType {
	tGameTypeInvalid = -1,
	tGameTypeOnePlayer = 0,
	tGameTypeSplitScreen = 1,
	tGameTypeNetwork = 2
};

enum eRaceType {
	tRaceTypeInvalid = -1,
	tRaceTypeArcade = 0,
	tRaceTypeQuickRace = 1,
	tRaceTypeLeague = 2,
	tRaceTypeBattle = 3,
	tRaceTypeBonusGame = 4,
	tRaceTypeTimeAttack = 5,
	tRaceTypeAdventureRace = 6,
	tRaceTypeFoyer = 7,
	tRaceTypeDemo = 8
};

enum eViewportSetup {
	tViewportSingle = 0,
	tViewportHorizontal = 1,
	tViewportVertical = 2
};

enum eLanguageType {
	tLanguageDanish = 0,
	tLanguageDutch = 1,
	tLanguageEnglish = 2,
	tLanguageAmerican = 3,
	tLanguageFrench = 4,
	tLanguageGerman = 5,
	tLanguageItalian = 6,
	tLanguageSpanish = 7,
	tLanguageSwedish = 8,
	NumLanguages = 9
};

class cGameManager;
extern cGameManager gTheGameManager;

class cLocalisationStringsManager;     // 0x74 the localisation object
class cSecondaryManager;         // 0x78 the front-end / game flow manager (ctor 0x426f20; gameflow.h)
typedef cSecondaryManager cHudResources;
struct cRaceManager;     // 0x7c "Race Manager" (ctor 0x40b9c0)
class cBattleManager;    // 0x80 "Battle Manager" (ctor 0x406040; battlemanager.h)
class cFoyerManager;      // 0x84 "Foyer Manager" (ctor 0x43a2f0; foyer.h)
class cStoryManager;         // 0x8c game progress / save data (ctor 0x410fc0; gameprogress.h)
class cHUDManager;       // 0x88 "HUD Manager" (ctor 0x432e40; hud.h)
class cOverlayTextureManager; // 0x90 PS2 pOverlayTextureManager (ctor 0x434240; hudgraphics.h)
class cNPCTextManager;      // 0x98 "NPC Text Manager" (ctor 0x45f9e0; voiceplayer.h)
class cTextBoxManager;   // 0x94 "Text Box Manager" (ctor 0x438e50; textbox.h)
class cBodypartManager;      // 0x9c "Bodypart Manager"
class cEffectsManager;   // 0xa4 "Effects Manager" (ctor 0x470c80)
class cSecondaryEffectsManager; // 0xa8 "SecondaryFX Manager" (ctor 0x478f30; secondaryfxmanager.h)
class cWeaponsManager;    // 0xac "Weapons Manager" (ctor 0x48fdd0; pickupmanager.h)
class cMenuManager;         // 0xb0 "Menu Manager" (ctor 0x41c310; frontend.h)
class cNetworkControl;    // 0xb8 "Network App Layer" (ctor 0x4935b0; gamenet.h, PS2 pNetControl)
class cBonusGameManager;        // 0xbc the current bonus game
class cSpecialCharManager; // 0xb4 (specialglyphs.h)
class cDemoManager;      // 0xc8 the attract mode (attractmode.h)
class cReverbAreaManager;    // 0xc4 "ReverbManager" (ctor 0x43d720)
class cLegoFontManager;  // 0xcc PS2 pFontManager (ctor 0x42ce60; fontset.h)
class cLoadingScreensManager;      // 0xd4 loading progress display (ctor 0x4338c0; unk4337b0.h)
class cLegoUniqueBlocks; // 0xa0 PS2 pUniqueBlocksManager (uniquebricks.h)
class cAIWorld;          // 0xc0 (aicommon.h view)
class cCollisionSFXManager;     // 0xd0 (legocar.h)
struct sObjectDesc;
class cScreenPrint;    // 0x9bdc "ScreenPrinter" (ctor 0x45f770; screenprinter.h)


// Parts of the "Game Manager" object (gTheGameManager, a cObject built at 0x406fa0 in the unit
// before this one) and of the structures it contains that the unit at 0x40a870 - 0x40b3e0
// implements. None of the names are known; this header only holds what these functions touch.

// A name of up to eight wide characters ("--------" when empty; the default player names are
// "1UP" and "2UP").
// SIZE 0x14
struct sPlayerName {
	sPlayerName();                          // 0x40aef0: fill with eight '-'
	sPlayerName(const char* p_name);        // 0x40af10: widen p_name into this
	sPlayerName(const wchar_t* p_name);     // 0x40af30
	int operator==(const sPlayerName& p_other) const; // PS2 name; absent from PS2 function list and no PC body (return type assumed)

	wchar_t m_chars[10]; // 0x00 (PS2 String)
};

// One best time (PS2 sBestTime).
// SIZE 0x18
struct sBestTime {
	// FUNCTION: LEGORACERS2 0x4071a0
	sBestTime() : m_time(-1.0f) {}
	sBestTime(const sPlayerName& p_playerName, float p_time) : m_playerName(p_playerName), m_time(p_time) {}

	sPlayerName m_playerName; // 0x00
	float m_time;             // 0x14
};

// Values of sMapping::m_kind (PS2 sMapping::SourceAxisDir, an int). UNSURE-NAME: ours, from the source control
// type MapController picks and the direction cControllerConfig reads from a pushed axis.
enum eMappingKind { tMappingButton = 0, tMappingAxisPositive = 1, tMappingAxisNegative = 2 };

// { kind, value } of one binding (PS2 sMapping): value is the button number, or the axis for an axis kind.
// SIZE 0x08
struct sMapping {
	sMapping() : m_kind(0), m_value(0) {}

	int m_kind;  // 0x00
	int m_value; // 0x04
};

// One player's controller configuration (PS2 sLegoControllerMappings), 0xac bytes; sGameData has two.
// SIZE 0xac
struct sLegoControllerMappings {
	// FUNCTION: LEGORACERS2 0x4071f0
	sLegoControllerMappings() {}
	void MapController(cController* p_controller); // send the configuration to the controller

	int m_joystickDeviceIndex;                // 0x00
	eDeviceType m_chosenDevice;               // 0x04 keyboard or joystick
	int m_analog;                             // 0x08
	sMapping m_keyboardAxisMappings[2];       // 0x0c
	sMapping m_keyboardButtonMappings[9];     // 0x1c used when m_chosenDevice is tKeyboard
	sMapping m_joystickButtonMappings[9];     // 0x64 used otherwise
};

// The best times at +0x244 of sGameData (PS2 cBestTimes), indexed [world * 5 + track - 1] and, for the bonus
// games, [world * 2 + difficulty].
// SIZE 0x708
class cBestTimes {
public:
	void SetBestLapTime(int p_world, int p_track, const sBestTime& p_entry);
	void SetBestRaceTime(int p_world, int p_track, const sBestTime& p_entry); // PS2 name (no PC body)
	void SetBestBonusTime(int p_world, int p_difficulty, const sBestTime& p_entry);
	sBestTime* GetBestLapTime(int p_world, int p_track);
	sBestTime* GetBestBonusTime(int p_world, int p_difficulty);

	sBestTime m_bestLapTimes[25];   // 0x000
	sBestTime m_bestRaceTimes[25];  // 0x258
	sBestTime m_bestBonusTimes[25]; // 0x4b0
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder)
	void GetBestRaceTime(int, int); // cBestTimes::GetBestRaceTime(int,int): absent from PS2 function list, no PC body
};

// Set of unlocked things, 0x20 bytes, at 0x350 of the Game Manager: two bit masks and a list of
// up to five ids.
// SIZE 0x20
struct cTrackLockData {
	int IsWorldUnlocked(int p_world) const; // PS2 name (no PC body; return type not attested)
	void UnlockAll(); // every track and bonus, every world in the list; PS2 name, UNSURE-NAME pairing
	cTrackLockData() { LockAll(); } // PS2? sBrickCreationWrapper::sBrickCreationWrapper
	void LockAll(); // reset // PS2? sBrickCreationWrapper::sBrickCreationWrapper
	void UnlockAllBonuses();
	int GetWorldUnlockOrder(int p_id) const;          // index of p_id in the list, or -1
	void UnlockWorld(int p_id);
	void UnlockTrack(int p_a, int p_b);
	int IsTrackUnlocked(int p_a, int p_b) const;
	void SetWorldVisited(unsigned int p_bit);
	int HasWorldBeenVisited(int p_bit) const;
	void UnlockBonus(int p_a, int p_b, int p_c);
	int IsBonusUnlocked(int p_a, int p_b) const;
	int GetBonusUnlockOrder(int p_a) const;
	void SetBonusCompleted(int p_a, int p_b);
	int IsBonusCompleted(int p_a, int p_b) const;
	void Merge(const cTrackLockData& p_other); // merge
	void UnlockAllTracksForUnlockedWorlds(int p_a, int p_b);
	// 0x42b200 is cSecondaryControls::IsControllerActive (inputstate.cpp): the same bit test on the first field.
	int IsControllerActive(int p_a) { return ((cSecondaryControls*) this)->IsControllerActive(p_a); }

	unsigned int m_trackLockData; // 0x00
	unsigned int m_bonusLockData; // 0x04
	int m_ids[5];           // 0x08 -1 terminated
	unsigned int m_visitedWorlds; // 0x1c
};

// The cars that start locked, by their index in DefaultCarNames. UNSURE-NAME: from the .ccd file names.
enum eLockableCar { tCarBugatti = 0xf, tCarRocketRacer = 0x25 };

// A set of unlock flags, one for each eLockableCar.
// SIZE 0x04
struct cCarLockData {
	cCarLockData() { LockAll(); }
	void LockAll(); // reset
	void UnlockAll();
	void UnlockCar(int p_id);
	int IsCarUnlocked(int p_id) const;
	void Merge(const cCarLockData& p_other);

	unsigned int m_flags; // 0x00
};


// Values of sInitRacerData::m_controlType (UNSURE-NAME: invented; named from behaviour in ChooseCars / SetRaceData:
// human player, computer racer, copy of another racer's car = time-attack ghost).
// tRacerControlNetwork (UNSURE-NAME, op138): a racer driven by network packets; gamenet hands every racer in this
// state to the computer when the host stops answering, and UpdateObject reads the controller for it like a human.
enum eRacerControl { tRacerControlHuman = 1, tRacerControlComputer = 2, tRacerControlNetwork = 3, tRacerControlCopy = 4 };

// Values of sInitRacerData::m_racerType (= cLegoRacer::m_racerType). UNSURE-NAME: invented, named from SetRaceData's
// choice by race type and boss world and the class cLegoRacer::CreateARacer builds for each (moved here from
// unk447190.cpp by op152 so gameflow / aisupervisor use the same names).
enum eRacerType {
	tRacerTypeNormal = 1,
	tRacerTypeMarsBoss = 2,
	tRacerTypeBonusGame = 3,
	tRacerTypeArcticBoss = 4,
	tRacerTypeDinoBoss = 5,
	tRacerTypeXalaxBoss = 6
};

// sRaceData::RacerData, PS2 sInitRacerData[8] (ps2_types: same layout and member names).
// SIZE 0x344
struct sInitRacerData {
	int m_racerID;                   // 0x00
	int m_networkID;                 // 0x04
	int m_racerType;                 // 0x08 kind of opponent (1..6)
	int m_controlType;               // 0x0c 1 = human, 2 = computer, 4 = copy of another racer
	int m_camera;                    // 0x10
	int m_startGridPos;              // 0x14
	int m_ghostMode;                 // 0x18
	int m_forceFeedback;             // 0x1c
	sBrickCreationWrapper m_bricks;  // 0x20
	Vector m_seatPos;                // 0x314
	sCarBuilderEntry* m_pWheelData;  // 0x320 PS2 sLegoWheelData*
	sCharacterInfo m_character;      // 0x324
	int m_male;                      // 0x334
	float m_wheelUpgrade;            // 0x338
	float m_shieldUpgrade;           // 0x33c
	float m_engineUpgrade;           // 0x340
};

// The description a racer is made from (PS2 sInitLegoRacer): one per player, at cGameManager + 0x110. The
// racer values are copies of that player's sInitRacerData.
// SIZE 0x5c
struct sInitLegoRacer : public sInitCObject {
	sInitLegoRacer(const sInitCObject& p_head, const sInitRacerData& p_racer) : sInitCObject(p_head)
	{
		m_racerID = p_racer.m_racerID;
		m_racerType = p_racer.m_racerType;
		m_controlType = p_racer.m_controlType;
		m_ghostMode = p_racer.m_ghostMode;
		m_pCamera = 0;
		m_forceFeedback = p_racer.m_forceFeedback;
		m_wheelUpgrade = p_racer.m_wheelUpgrade;
		m_shieldUpgrade = p_racer.m_shieldUpgrade;
		m_engineUpgrade = p_racer.m_engineUpgrade;
	}

	int m_racerID;         // 0x34
	int m_networkID;       // 0x38 (not set by the constructor)
	int m_racerType;       // 0x3c
	int m_controlType;     // 0x40
	int m_ghostMode;       // 0x44
	void* m_pCamera;       // 0x48
	int m_forceFeedback;   // 0x4c
	float m_wheelUpgrade;  // 0x50
	float m_shieldUpgrade; // 0x54
	float m_engineUpgrade; // 0x58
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
class cOverlayTextureManager;
class cTextBoxManager;
class cNPCTextManager;
class cKillSphereSupervisor;
class cMenuManager;
class cNetworkControl; // gamenet.h
class cGmObj0xc8;
class cLegoFontManager;
class cLoadingScreensManager;
class cCredits;
class cLegoWorld;
struct sInitLegoRacer;
class cScreenPrint;
class cCamera;
// cHudResources (0x78): gamemanager.h typedef of cSecondaryManager.
class cLegoRacer;
struct cRect;

// UNSURE-NAME: values of sRaceData::m_worldID (an int in PS2), from the track directory names "sandybay", "arctic", "dino", "mars", "xalax".
enum eWorldID { tWorldSandyBay = 0, tWorldArctic = 1, tWorldDino = 2, tWorldMars = 3, tWorldXalax = 4 };

// The race set-up and the league state (PS2 sRaceData; member names from PS2, the PC copy is the PS2 one + 0x18).
// cGameManager + 0x80ec; gpRaceData (0x53e3c0) points at it.
// SIZE 0x1af0
struct sRaceData {
	eGameType m_gameType;          // 0x0000
	int m_adventureMode;           // 0x0004
	eRaceType m_raceType;          // 0x0008
	int m_worldID;                 // 0x000c
	int m_trackID;                 // 0x0010
	int m_numberOfLaps;            // 0x0014
	int m_numberOfRacers;          // 0x0018
	eViewportSetup m_viewportSetup; // 0x001c
	float m_currentDifficulty;     // 0x0020
	int m_catchUp;                 // 0x0024
	class cLegoRacer* m_pRacer[8]; // 0x0028 the players: AI / driver objects (aisupervisor.h)
	class cTerrain2* m_pBaseTerrain; // 0x0048 PS2 cLegoTerrain (registers itself)
	sInitRacerData m_racerData[8]; // 0x004c
	int m_numLeagueRaces;          // 0x1a6c
	int m_currLeagueRace;          // 0x1a70
	int m_numLeagueWins;           // 0x1a74
	int m_leagueWorldIDs[10];      // 0x1a78
	int m_leagueTrackIDs[10];      // 0x1aa0
	int m_leagueNumLaps[10];       // 0x1ac8

	class cLegoRacer* FUN_inline_Racer(int p_index) { return m_pRacer[p_index]; }
};

// The initialised pointer at 0x53e3c0 = &gTheGameManager.m_raceData (defined in gamemgr.cpp).
extern sRaceData* gpRaceData;

// The saved game / settings block (PS2 sGameData, 0x7fbc bytes; cGameManager + 0x130, the pointer at 0x53e3bc).
// SIZE 0x7fbc
struct sGameData {
	void SetPlayerName(const sPlayerName& p_name, int p_index); // 0x40ad30

	float m_version;                                   // 0x0000
	sPlayerName m_playerName[2];                       // 0x0004
	int m_numberOfLapsPerTrack[25];                    // 0x002c [world * 5 + track - 1]
	int m_numberOfRacers;                              // 0x0090
	eViewportSetup m_viewportSetup;                    // 0x0094
	float m_musicVolume;                               // 0x0098
	float m_sFXVolume;                                 // 0x009c
	int m_soundQuality;                                // 0x00a0
	int m_catchUp;                                     // 0x00a4
	int m_rumbleOn[2];                                 // 0x00a8
	eLanguageType m_language;                          // 0x00b0
	sLegoControllerMappings m_controllerMappings[2];         // 0x00b4
	int m_detailLevel;                                 // 0x020c
	int m_imageQuality;                                // 0x0210
	int m_graphicsCompression;                         // 0x0214
	eVideoRAMScheme m_vRAMSchemeGame;                  // 0x0218
	eVideoRAMScheme m_vRAMSchemeSecondaries;           // 0x021c
	cTrackLockData m_trackLockData;                    // 0x0220
	cCarLockData m_carLockData;                        // 0x0240
	cBestTimes m_bestTimes;                            // 0x0244
	sBrickCreationWrapper m_garageCars[40];            // 0x094c 8 saved cars per world
	sCharacterInfo m_storedCharacters[2];              // 0x7f6c
	int m_lastSelectedCharacter[2];                    // 0x7f8c
	int m_lastSelectedCar[2];                          // 0x7f94
	int m_lastSelectedWorld;                           // 0x7f9c
	enum { c_flagCount0x80d0 = 5 };
	int m_lastSelectedTrack[c_flagCount0x80d0];        // 0x7fa0 flags, all set to 1 by InitialiseGameData (one loop)
	unsigned int m_magicNumber;                        // 0x7fb4
	int m_checkSum;                                    // 0x7fb8
};

// The Game Manager object (0x5543f8, gamemanager.h): a cObject (name "Game Manager", built from its
// own description at 0x5542c0 by 0x406f40). Several units read its sub-object pointers 0x78 - 0xd4
// as globals 0x554470 - 0x5544cc (gamemanager.h); 0x53e3bc / 0x53e3c0 point at +0x130 / +0x80ec.
// Unit 0x406dd0 - 0x40a870 (gamemgr.cpp) and 0x40a870 - 0x40b3e0 (gamemanager.cpp).

// PS2 sGameToolsRemovable.
// SIZE 0x04
struct sGameToolsRemovable {
	cScreenPrint* m_pScreenPrinter; // 0x00
};

// PS2 sInitGameManager (cGameManager::cGameManager(sInitGameManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitGameManager : public sInitCObject {
	sInitGameManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// PS2 names the type; UNSURE-NAME: the enumerators are ours, from the music directory PlayMusic picks and its callers
// (2 and 0 both give "menu"; 1 and 4 the current world's).
enum eMusicType { tMusicMenu = 0, tMusicWorld = 1, tMusicFoyer = 2, tMusicBonus = 3, tMusicWorld2 = 4 };

// SIZE 0x9be0
// VTABLE: LEGORACERS2 0x52f528
class cGameManager : public cObject {
public:
	cGameManager(sInitGameManager* p_desc); // 0x406fa0
	virtual ~cGameManager();                 // 0x4071d0 (deleting), 0x407240
	virtual void InitialiseObject();             // slot 4: 0x407250
	virtual int UpdateObject(float p_time);    // VTable0x18: slot 6: 0x4082a0
	virtual void ShutDownObject();             // slot 7: 0x407f40
	// FUNCTION: LEGORACERS2 0x4071c0
	virtual int GetObjectSize() { return 0x9be0; } // slot 20

	cEffectsManager* GetEffectsManager(); // returns m_pEffectsManager. UNSURE-NAME

	// Empty: 0x479030, the shared bare ret the original link folded many empty functions into.
	// It is annotated as cSecondaryEffectsManager::Render, so call that copy.
	void FUN_00479030();

	void InitialiseGameData();  // reset the whole manager
	void InitialiseRaceData();  // reset the race state
	void InitialiseInitRaceData();  // set up the eight default players in the data at 0x53e3c0 (ignores this)
	void RegisterMaterialAnimators();  // register the animated material callbacks (materialfx.cpp; ignores this)
	void UnregisterMaterialAnimators();  // unregister them
	int CheckCD(); // the language export file is on a CD-ROM drive. UNSURE-NAME
	void ReinitialiseObjectsAndManagers();
	void DestroyCameras();
	void SetCamerasActive();
	void AssignController(cLegoRacer* p_racer);   // PS2 AssignController(cLegoRacer*)
	void UnassignController(cLegoRacer* p_racer); // PS2 UnassignController(cLegoRacer*)
	void SetHumanInputRecorded(cLegoRacer* p_racer, int p_value);
	void LoadEverPresentThings(int p_a);
	void DestroyEverPresentThings(int p_a);
	void FixUpFonts();
	void CachePlayerExpressions(int p_a);
	void SetDefaultPlayerNames();
	void ResetInGameManagers();
	void DestroyInGameManagers();
	void LoadWorld();
	void DestroyWorld();
	sFileName& GetWorldName(int p_level);
	void SetDefaultControllerMappings(sLegoControllerMappings* p_config, eDeviceType p_mode, int p_index);
	void PlayMusic(eMusicType p_track, int p_fade);
	void PlayBootVideos();
	int LanguageSetting(int p_set, int* p_language); // read (p_set 0) or store the language in the registry. UNSURE-NAME
	int GetLR2DirectoryPath(char** p_path, int p_cd);
	void SetUpPhotoDirectory(); // screenshots go to <user data>\Photos. UNSURE-NAME
	void GetUserDataPath(char* p_path, int p_create); // My Documents\Games\LEGO Racers 2, created when p_create. UNSURE-NAME
	void LoadFoyer();
	void LoadTrack();
	void CreateInGameManagers(float p_a, float p_b);
	void CreateCameras();
	void CreateCamera(int p_index, const cRect& p_viewport, int p_a, int p_flag);
	void ResetCameraViewports();
	void DestroyFoyer();
	void StopMusic(); // does not use this
	void DestroyTrack();
	// Unit 0x45e930 (not decompiled; the car / AI code calls them on the manager).
	void RemoveFromShieldAnimator(class cRenderObject* p_model);
	void AddToTankTrackAnimator(cRenderObject* p_a, class cMobilePhysics* p_b, int p_c);
	void RemoveFromTankTrackAnimator(cRenderObject* p_a);
	void SetShieldAnimator(class cRenderObject* p_model, float p_a);
	void AddToShieldAnimator(class cRenderObject* p_model, float p_a);

	eGameStateType m_gameState;    // 0x58 PS2 GameState
	int m_waiting;               // 0x5c
	int m_nextWorld;               // 0x60
	int m_initialisedOK;               // 0x64
	int m_bootVideosPlayed;               // 0x68
	cPauseDetector* m_pPauseDetector;   // 0x6c
	cLegoPauseController* m_pPauseController;     // 0x70
	cLocalisationStringsManager* m_pLocalisationStringsManager;    // 0x74
	cHudResources* m_pSecondaryManager;    // 0x78 (0x554470)
	cGmObj0x7c* m_pRaceManager;       // 0x7c
	cBattleManager* m_pBattleManager;       // 0x80
	cFoyerManager* m_pFoyerManager;       // 0x84
	cHUDManager* m_pHUDManager;      // 0x88 PS2 pHUDManager
	cStoryManager* m_pStoryManager;       // 0x8c
	cOverlayTextureManager* m_pOverlayTextureManager; // 0x90 PS2 pOverlayTextureManager
	cTextBoxManager* m_pTextBoxManager;       // 0x94
	cNPCTextManager* m_pNPCTextManager;       // 0x98
	cBodypartManager* m_pBodypartManager; // 0x9c PS2 pBodypartManager
	cLegoUniqueBlocks* m_pUniqueBlocksManager; // 0xa0 PS2 pUniqueBlocksManager
	cEffectsManager* m_pEffectsManager;  // 0xa4
	cSecondaryEffectsManager* m_pSecondaryEffectsManager; // 0xa8
	cWeaponsManager* m_pWeaponsManager;   // 0xac
	cMenuManager* m_pMenuManager;        // 0xb0 "Menu Manager" (frontend.h)
	cSpecialCharManager* m_pSpecialCharManager; // 0xb4 PS2 cLegoSpecialCharManager*
	cNetworkControl* m_pNetControl;  // 0xb8 PS2 pNetControl
	cBonusGameManager* m_pBonusGameManager; // 0xbc PS2 cBonusGameManager*
	cKillSphereSupervisor* m_pKillSphereSupervisor; // 0xc0 PS2 pKillSphereSupervisor
	cReverbAreaManager* m_pReverbAreaManager; // 0xc4 PS2 pReverbAreaManager
	cDemoManager* m_pDemoManager;     // 0xc8
	cLegoFontManager* m_pFontManager; // 0xcc
	cCollisionSFXManager* m_pCollSFXManager; // 0xd0 PS2 pCollSFXManager
	cLoadingScreensManager* m_pLoadingScreensManager;   // 0xd4
	cCredits* m_pEndCredits;      // 0xd8
	cLegoWorld* m_pWorld;         // 0xdc
	int m_loadedWorldID;               // 0xe0
	cCamera* m_pCameras[3];       // 0xe4
	cController* m_pControllers[8];   // 0xf0 PS2 cController*[8]
	sInitLegoRacer* m_pRacerInitData[8]; // 0x110
	sGameData m_gameData;                   // 0x130 (the pointer at 0x53e3bc)
	sRaceData m_raceData;                   // 0x80ec (the pointer at 0x53e3c0)
	sGameToolsRemovable m_tools;              // 0x9bdc PS2 Tools
};

extern sGameData* gpGameData;





#endif // GAMEMANAGER_H
