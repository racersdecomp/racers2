#ifndef GAMEFLOW_H
#define GAMEFLOW_H

#include "app.h"

#include "carbrickdisplay.h"
#include "minifigfactory.h"
#include "objectlist.h"
#include "gamemanager.h"
#include "tipbox.h"
#include "terrain.h"
#include "light.h"
#include "uniquebricks.h"
#include "chardb.h"
#include "inputstate.h"

#include "random.h"
#include "objectlist.h"

class cCamera;
class cCircularThing;
class cSoundVoice;

// Unit 0x426d40 - 0x42af50: the object that runs the game's top level flow (front end screens,
// loading and saving the game, track / race hand-over). Created on the stack of the main function
// (0x4262.. region, via 0x426f20). Its state field at 0x58 selects what FUN_00427a00 (the per frame
// update) does: 0 start up, 1 wait for the disc, 2 front end menus, 3 / 4 / 5 save game load /
// save / settings, 6 and 7 car builder / race set-up screens, 8 restart, 9 idle. Neither the
// class name nor the screens' real names are known; "cGameFlow" is a guess.

// Placeholder declarations for the classes the flow object points at. Only the members the
// decompiled functions use are listed; the bodies are in gameflow_stubs.cpp.

// Object at 0x53e3bc: the player settings (sound volumes, track / lap options, ...).
struct sGfSettings {
	char m_unk0x00[0x04];
	char m_unk0x04[0x90]; // 0x04 two records of 0x14 bytes (controller set-up)
	eViewportSetup m_viewportSetup;        // 0x94
	void SetPlayerName(const void* p_record, int p_index); // 0x40ad30: copy a record in
	float m_unk0x98;      // 0x98 volume
	float m_unk0x9c;      // 0x9c volume
	int m_unk0xa0;        // 0xa0
	int m_unk0xa4;        // 0xa4
	int m_unk0xa8;        // 0xa8
	int m_unk0xac;        // 0xac
	eLanguageType m_language;        // 0xb0
	char m_unk0xb4[0x158];
	int m_unk0x20c;       // 0x20c
	int m_unk0x210;       // 0x210
	int m_unk0x214;       // 0x214
	eVideoRAMScheme m_vRAMSchemeGame; // 0x218
	eVideoRAMScheme m_vRAMSchemeSecondaries;          // 0x21c
};

struct sGfRaceCarInfo {
	char m_unk0x00[0x3c];
	int m_unk0x3c; // 0x3c
};

struct sGfRaceCar {
	char m_unk0x00[0x120];
	sGfRaceCarInfo* m_unk0x120; // 0x120
};

// Object at 0x53e3c0: the race set-up.
struct sGfRace {
	eGameType m_gameType;
	int m_adventureMode;
	eRaceType m_raceType;
	int m_worldID;
	int m_trackID;
	int m_numberOfLaps;
	int m_unk0x18; // number of players
	eViewportSetup m_viewportSetup;
	float m_currentDifficulty;
	int m_catchUp;
	sGfRaceCar* m_unk0x28[4]; // 0x28
	char m_unk0x38[0x1a70 - 0x38];
	int m_unk0x1a70;          // 0x1a70
	int m_unk0x1a74;          // 0x1a74
	int m_unk0x1a78[10];      // 0x1a78
	int m_unk0x1aa0[10];      // 0x1aa0
	int m_unk0x1ac8[10];      // 0x1ac8
};

// gpGameData: a Game Manager member / pointer (gamemanager.h, terrain.h); sGfSettings is a view.
// gpRaceData: a Game Manager member / pointer (gamemanager.h, terrain.h); sGfRace is a view.

// One player record of the race set-up: 0x344 bytes, from 0x4c in sGfRace (= sGamePlayerSlot, terrain.h).
struct sGfTable570e08 {
	int m_d[10];
};
struct sGfPlayer {
	int m_unk0x00[2];
	int m_unk0x08;          // 0x08: kind of opponent (1..6)
	int m_type;             // 0x0c: 1 = human, 2 = computer, 4 = copy of another player
	int m_unk0x10;
	int m_unk0x14;          // 0x14: finishing order slot
	int m_unk0x18;          // 0x18: for type 4, the player to copy
	int m_unk0x1c;
	sBrickCreationWrapper m_car; // 0x20
	int m_unk0x314[3];
	sGfTable570e08* m_unk0x320; // 0x320
	sCharacterInfo m_color;       // 0x324
	float m_unk0x334[4];    // 0x334
};
inline sGfPlayer* GfPlayer(int p_index)
{
	return (sGfPlayer*) ((char*) ((sGfRace*) gpRaceData) + 0x4c + p_index * sizeof(sGfPlayer));
}

// The character table at 0x543734 (name, model, ...) and the model choice tables.
struct sGfCharacter {
	char* m_name;
	int m_model;
	int m_unk0x08[3];
};
struct sTextBoxSpeaker;
extern sTextBoxSpeaker g_textBoxSpeakers[];
// 0x543734 is +0x0c of the speaker table at 0x543728 (textbox.h g_textBoxSpeakers, 0x14-byte entries): each
// character entry is a speaker's name and voice set followed by the next speaker's ids.
#define g_unk0x543734 ((sGfCharacter*) ((char*) g_textBoxSpeakers + 0xc))
extern int NumCarsPerWorld[5];
extern int FirstCarsPerWorld[5];
extern int NumUnlockableCars; // gameflow.cpp, 0x53ee64
extern int DefaultNumberOfLapsPerTrack[25]; // gameflow.cpp, 0x53ee68
#define g_unk0x5538c8 UniqueBrickNamesFile // uniquebricks.cpp
// 0x5537e8 / 0x553140 are carbuilder.cpp g_uniqueBricksGeneric / UniqueBrickNamesWorldSpecific (read as file names).
extern sFileName g_uniqueBricksGeneric;
struct sBrickFileList;
extern sBrickFileList UniqueBrickNamesWorldSpecific;
// gTheGameManager.m_pControllers: gamemanager.h.
// 0x570e08 is declared as char[] in gamemanager.h.
#define g_gfTable570e08 ((sGfTable570e08*) WheelData)
int GetNumberOfRacers(int p_a);

// gTheGameManager.m_bootVideosPlayed: gamemanager.h.
extern int pNVRResource;

struct sGfBlockA {
	unsigned int m_d[0x1fef];
};
struct sGfSaveBuf {
	unsigned int m_d[0x277c];
};
struct sGfBlockB {
	unsigned int m_d[0x78d];
};
extern sGfSaveBuf LoadSaveDataBuffer; // the 0x9df0-byte GameSave file image
// 0x569b14 / 0x569b18 / 0x569b1c / 0x56b94c are fields of that image (the file is read into it whole), not
// separate globals: +0x7fb4 the 0xf00cf00c magic (the settings block's last dwords), +0x7fb8 the settings
// checksum, +0x7fbc the progress block, +0x9dec its checksum. As separate globals the checks of 0x4285a0 always
// failed, so a saved game's settings (texture detail etc.) were never loaded.
#define g_unk0x569b14 (*(unsigned int*) ((char*) &LoadSaveDataBuffer + 0x7fb4))
#define g_unk0x569b18 (*(int*) ((char*) &LoadSaveDataBuffer + 0x7fb8))
#define g_unk0x569b1c (*(sGfBlockB*) ((char*) &LoadSaveDataBuffer + 0x7fbc))
#define g_unk0x56b94c (*(int*) ((char*) &LoadSaveDataBuffer + 0x9dec))
// gTheGameManager.m_pOverlayTextureManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG554488 is a view.
extern const char* g_unk0x53eecc;
extern const char* g_unk0x53eed0;

// gTheGameManager.m_pStoryManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfProfile is a view.

int FUN_004b4a60(const char* p_switch);

// The application object through the two slots 0x428270 uses with one argument (cApplication's own
// declarations of 0x80 / 0x84 take other arguments).
class cGfAppView {
public:
	virtual void LoadConfigFile() = 0;
	virtual void SaveConfigFile() = 0;
	virtual void VTable0x08() = 0;
	virtual void GetVersionNumber() = 0;
	virtual void DisplayStatus() = 0;
	virtual void IsEditor() = 0;
	virtual void ForceMainLoop() = 0;
	virtual void DoNotProcessAppMainLoop() = 0;
	virtual void MessageIsNotASpecialCase() = 0;
	virtual void DoNotWaitForWindowsMessages() = 0;
	virtual void EndAppMainLoop() = 0;
	virtual void GetAppName() = 0;
	virtual void DrawLines() = 0;
	virtual void DrawOverdrawMap() = 0;
	virtual void WindowProcessor() = 0;
	virtual void GetMainIconHandle() = 0;
	virtual void GetMainKeyboardAccelerators() = 0;
	virtual void PerformPreEngineInit() = 0;
	virtual void PerformPostEngineInit() = 0;
	virtual void memGetHeapSize() = 0;
	virtual void memGetMaxMallocs() = 0;
	virtual void memFatalOnFragment() = 0;
	virtual void eMemUsedWillChange() = 0;
	virtual void GetvizMaxIndices() = 0;
	virtual void GetvizMaxVertices() = 0;
	virtual void GetMaxcObjects() = 0;
	virtual void AllowListRealloc() = 0;
	virtual void VisualiseCollisionShells() = 0;
	virtual void GetPhysicsFPS() = 0;
	virtual void GetVersionNum() = 0;
	virtual void GetSecondsPerFrame() = 0;
	virtual void IsNTSCBuild() = 0;
	virtual int GetDisplayMode(int p_a) = 0;
	virtual void SetDisplayMode(int p_a) = 0;
};

// Objects of other units that the flow's menu handler calls into (placeholders).
struct cRaceManager;
typedef cRaceManager cGfG554474; // the Race Manager (racemanager.h)
// The battle manager (0x554478) is battlemanager.h cBattleManager.
// The foyer controller (0x55447c) is foyer.h cFoyerManager.

// gTheGameManager.m_pRaceManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG554474 is a view.
// gTheGameManager.m_pBattleManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG554478 is a view.
inline cFoyerManager* GfFoyer()
{
	return gTheGameManager.m_pFoyerManager;
}
// gTheGameManager.m_pNetControl: the Game Manager's cNetworkControl (gamenet.h; m_mode 3 = no network game).
// gTheGameManager.m_pBonusGameManager: the cBonusGameManager (gamemanager.h); slot 0x58 Restart, 0x5c QuitBonus.

void IQuiteEnjoyedThatSoLetsDoItAgain();
void LetsGoNextRaceDriverTypePeople();
void ThatsItManGameOverManGameOver();

// The movie player returned by GetVideoPlayer: slot 0 plays a file.
// The movie player returned by GetVideoPlayer: slot 0 plays a file (w/g46 called it cGmMoviePlayer).
// VTABLE: LEGORACERS2 0x53496c
class cGmMoviePlayer {
public:
	~cGmMoviePlayer() {} // (the static's atexit function, 0x49a3d0)

	virtual void PlayVideo(const char* p_name, int p_loop); // 0x49a3e0
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void StopVideo() {}                             // 0x479030
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int IsVideoPlaying() { return 0; }                   // 0x473140
};
cGmMoviePlayer* GetVideoPlayer();

int FUN_004b4b30(const char* p_switch);
// 0x427e90 / 0x427ea0: cSecondaryManager methods (they ignore this; callers pass the flow object).
int FUN_0042af30();


// Objects the flow object owns.
// The input set (0x78; 0x48 bytes) is inputstate.h cSecondaryControls.
typedef cSecondaryControls cGfInput;

class cLegoMiniFig; // minifig.h




// The brick list and its init block: uniquebricks.h.

// The pointer at 0x7c is mousecursor.h cMouseControl.
class cMouseControl;
typedef cMouseControl cGfObj7c;
typedef cBodypartManager cGfG554494; // the object at 0x554494 (chardb.h)
// gTheGameManager.m_pNPCTextManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG554490 is a view.
// gTheGameManager.m_pDemoManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544c0 is a view.

// 0x80 is backdrop.h cSecondaryBackGroundManager.
class cSecondaryBackGroundManager;
typedef cSecondaryBackGroundManager cGfMenuA;
// 0x84 is tipbox.h cMenuBoxManager.
// 0x88 is gfmenuc.h cCircularThing (0xac bytes).
// 0x8c is textpair.h cMessageBox.
class cMessageBox;
typedef cMessageBox cGfMenuD;
// 0x6c is carbuilderscreen.h cCarBuilderManager (0x27e4 bytes).
class cCarBuilderManager;
typedef cCarBuilderManager cGfScreen6c;
// The object returned by FUN_004c1d30: creates and releases a handle for the disc check.
class cGfDisc {
public:
	virtual void VTable0x00();
	virtual void OnBootCheck();
	virtual int CreateResource(const char* p_a, const char* p_b, const char* p_c, int p_d, int p_e, const char* p_f);
	virtual void DestroyResource(int p_handle);
};
// FUN_004c1d30 returns the disc object (unk53648c.h cUnk0x5364c0); cGfDisc is a view of it.
// 0x17c is cheatinput.h cLegoCheatDetector.
class cLegoCheatDetector;
typedef cLegoCheatDetector cGfMenuE;
// 0x5544a8 is frontend.h cMenuManager (the Menu Manager, 0x2b4 bytes).
class cMenuManager;
typedef cMenuManager cGfMenuF;
// The object at 0x5543f8 is the Game Manager (gamemanager.h).
typedef cGameManager cGfSaveSystem;
// gTheGameManager.m_pMenuManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfMenuF is a view.

// gTheGameManager.m_pLoadingScreensManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544cc is a view.
// gTheGameManager.m_pReverbAreaManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544bc is a view.
// g_unk0x67a418: patch.h (an sInitCObject).

// gTheGameManager.m_pSpecialCharManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544ac is a view.
// gTheGameManager.m_pFontManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544c4 is a view.
// 0x67a500 is window.h g_unk0x67a4a0.m_destroyRequested.
// gTheGameManager.m_gameState: gamemanager.h.
// gTheGameManager.m_waiting: gamemanager.h.
extern sFileName LocalisationFileRootName; // the text file name (gamemgr.cpp)
// 10 front end sound files (0x53ed54), then 0x2e car builder model files (0x53ed7c; 0x4270a0).
extern const char* g_unk0x53ed54[10]; // followed in memory by DefaultCarNames (gamemanager.h): the original indexes past 10
extern char LocalisationFileExtensions[9][4];
inline cGfSaveSystem* GfSave()
{
	return &gTheGameManager;
}


// The next value of the second random number generator (inlined by the callers).
inline unsigned int FUN_inline_NextRandom()
{
	cRandomInt* r = &cRandom::GetRandomWrapper()->m_int1;
	r->m_seed = r->m_mul * r->m_seed + r->m_add;
	return r->m_seed;
}

struct sLegoControllerMappings; // PS2 type (hdr28)

// The Game Manager's m_unk0x78 (gTheGameManager.m_pSecondaryManager, ctor 0x426f20); hudwidget.h and the other users
// call it cHudResources (typedef in gamemanager.h).
// SIZE 0x4f8
// PS2 enums of cSecondaryManager.
enum eSecStateType {
	tSSInit = 0,
	tSSBoot = 1,
	tSSMenu = 2,
	tSSLoad = 3,
	tSSSave = 4,
	tSSCheckSpace = 5,
	tSSCharacterBuilder = 6,
	tSSCarBuilder = 7,
	tSSVideo = 8,
	tSSSleep = 9
};

enum eSecBootState {
	tSecBSInactive = -1,
	tSecBSPS2Init = 0,
	tSecBSFinished = 1
};

enum eSecLoadSaveState {
	tSecLSInactive = 0,
	tSecLSBegin = 1,
	tSecLSInterrogating = 2,
	tSecLSAskToStartGame = 3,
	tSecLSAskToOverwriteGame = 4,
	tSecLSAskToFormat = 5,
	tSecLSFormatting = 6,
	tSecLSOpening = 7,
	tSecLSAccessing = 8,
	tSecLSClosing = 9,
	tSecLSFinish = 10
};

// VTABLE: LEGORACERS2 0x5304e0
class cSecondaryManager : public cObject {
public:
	static void RequestExitGame(); // 0x42a860 (PS2 cSecondaryManager::RequestExitGame)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSecondaryManager(sObjectDesc* p_desc);
	void CheckGameIsNotRunningStraightOffCDCosThatWouldBeVeryNaughtyAccordingToLego(); // PS2 name (no PC body; return type not attested)
	void SetMemoryCardSlot(int p_slot); // PS2 name (no PC body; return type not attested)
	int IsYesNoSubMenuActive();
	int GetLastYesNoSubMenuResult();
	int FUN_00428bf0();                // ignores this
	struct sGfRaceCar* InformRaceHasFinished(); // ignores this
	~cSecondaryManager();

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18: slot 6: the per frame update
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x427060
	virtual int GetObjectSize() { return sizeof(*this); }

	void LoadSounds(int p_a);
	void RemoveSounds();
	void SetSoundSettings();
	void SetSoundQuality();
	void Begin();
	void StartMenu(eMenuType p_a);
	void RestartMenu();
	void StartYesNoSubMenu(const sVec2& p_a, int p_b, int p_c, int p_d, int p_e, int p_f);
	void FUN_00428540();
	int CalculateCheckSum(unsigned char* p_data, int p_size);

	int FUN_004285a0();
	int FUN_00429400();
	void SetUpStuffAfterLoadingGameData();
	int FUN_00429620(const sDisplayMode* p_mode);
	int GetButtonPressed(int p_mask);
	int GetCamera3D(cObject*& p_out);
	void ReturnCamera3D(cObject*& p_out, int p_id);
	int GetMiniFig(cLegoMiniFig*& p_out);
	void ReturnMiniFig(cLegoMiniFig*& p_out, int p_unused);
	int GetAmbientLight(cAmbientLight*& p_out);
	void ReturnAmbientLight(cAmbientLight*& p_out, int p_unused);
	int GetDirectionalLight(cDirectionalLight*& p_out);
	void ReturnDirectionalLight(cDirectionalLight*& p_out, int p_id);
	void LoadGame();
	void FUN_004293b0();
	void CheckMemCardSpace();
	void SetScreenResolution(int p_value);
	void StartCharacterBuilder(int p_a);
	void StartCarBuilder(int p_a, int p_b);
	void SetVideoToPlay(const char* p_name);

	void UpdateMenu(sEdgeControlData* p_a, float p_time);
	void UpdateLoadSave(float p_time);
	void SetRaceData();
	void ChooseCars();
	int ChooseAIPlayers(sCharacterInfo* p_characters, int* p_models);
	void StartFrontEnd(int p_a);
	void FinishFrontEnd(int p_a);
	void LoadLanguageStrings();
	void DestroyLanguageStrings();
	void SetNewLanguage(int p_index);
	void DestroyStuffNeededForCDCheck();
	void StartTheRace(int p_a);
	void FindAndStoreAvailableScreenReses();
	void ResetCameraViewport();
	void FindKeyboardLayoutType();

	int DoCDCheck(int p_a);
	void LoadStuffNeededForCDCheck();

	eSecStateType m_secState;          // 0x58 PS2 SecState
	eSecLoadSaveState m_loadSaveState;      // 0x5c
	eSecBootState m_bootState;          // 0x60
	int m_frontEndStarted;                    // 0x64
	int m_minimalFrontEndWorldID;                    // 0x68
	cGfScreen6c* m_pCarBuilder;          // 0x6c
	class cCharacterBuilderManager* m_pCharacterBuilder; // 0x70 PS2 pCharacterBuilder (unk463b60.h)
	cLegoUniqueBlocks* m_pUniqueBlocksManager;     // 0x74 the brick table
	union {
		cGfInput* m_pControls;          // 0x78
		cSecondaryControls* m_input;
	};
	union {
		cGfObj7c* m_pMouseControl;          // 0x7c
		cMouseControl* m_cursor;
	};
	cGfMenuA* m_pBackGroundManager;              // 0x80
	cMenuBoxManager* m_pMenuBoxManager;              // 0x84
	cCircularThing* m_pCircularThing;              // 0x88
	cGfMenuD* m_pMessageBox;              // 0x8c
	sFileName m_videoName;              // 0x90
	cCamera* m_pCamera;              // 0x110
	cCamera* m_pCamera3D[3];         // 0x114
	int m_camera3DKey[3];                // 0x120
	cLegoMiniFig* m_pMiniFig;         // 0x12c PS2 pMiniFig
	int m_miniFigKey;                   // 0x130
	cAmbientLight* m_pAmbLight;        // 0x134
	int m_ambLightKey;                   // 0x138
	cDirectionalLight* m_pDirLight[3]; // 0x13c
	int m_dirLightKey[3];                // 0x148
	cSoundVoice* m_pSounds[10];      // 0x154
	cGfMenuE* m_pCheatDetector;             // 0x17c
	sBrickCreationWrapper* m_pCarCreationData[0x2e]; // 0x180 "Secondaries CCD Store": the saved cars
	int m_loadSaveSuccess;                   // 0x238
	int m_loadSaveAborted;                   // 0x23c
	int m_memoryCardSlot;                   // 0x240
	int m_formatAskCounter;                   // 0x244
	int m_interrogateCounter;                   // 0x248
	int m_newFileCreated;                   // 0x24c
	int m_memCard1NotPresent;                   // 0x250
	int m_memCardFull;                   // 0x254
	int m_memCardCheckOK[3];                // 0x258
	sDisplayMode m_unk0x264[0x32];    // 0x264
	int m_numAvailableScreenReses;                   // 0x4bc
	int m_cdCheckActive;                   // 0x4c0
	int m_pCDCheckStrings[2];                // 0x4c4
	eLanguageType m_keyboardLayoutLanguage; // 0x4cc PS2 m_KeyboardLayoutLanguage
	void* m_pLanguageStringsBuffer;   // 0x4d0
	void* m_pLanguageStrings[9];      // 0x4d4
	const wchar_t* GetButtonString(const sLegoControllerMappings& p_mappings, int p_button); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
};

// cCarDisplay's default constructor takes the unique-brick table at 0x74 of this object.
inline cCarDisplay::cCarDisplay() : m_unk0x04((char*) gTheGameManager.m_pSecondaryManager->m_pUniqueBlocksManager), m_count(0), m_newCar(0) {}

#endif // GAMEFLOW_H
