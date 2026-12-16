#ifndef GAMEFLOW_H
#define GAMEFLOW_H

class cTextString;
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


// gpGameData: sGameData, gamemanager.h.

struct sGfTable570e08 {
	int m_d[10];
};

// The character table at 0x543734 (name, model, ...) and the model choice tables.
struct sTextBoxSpeaker;
extern int NumCarsPerWorld[5];
extern int FirstCarsPerWorld[5];
extern int NumUnlockableCars; // gameflow.cpp, 0x53ee64
extern int DefaultNumberOfLapsPerTrack[25]; // gameflow.cpp, 0x53ee68
#define g_unk0x5538c8 UniqueBrickNamesFile // uniquebricks.cpp
// 0x5537e8 / 0x553140 are carbuilder.cpp g_uniqueBricksGeneric / UniqueBrickNamesWorldSpecific (read as file names).
struct sBrickFileList;
// gTheGameManager.m_pControllers: gamemanager.h.
// 0x570e08 is declared as char[] in gamemanager.h.
#define g_gfTable570e08 ((sGfTable570e08*) WheelData)

// gTheGameManager.m_bootVideosPlayed: gamemanager.h.
extern int pNVRResource;

// The 0x9df0-byte GameSave file image (PS2 Secondaries.cpp LoadSaveDataBuffer, 40432 bytes .bss): the settings
// block (sGameData, 0x7fbc: MagicNumber 0xf00cf00c at 0x7fb4, CheckSum at 0x7fb8) then the story block (sSaveData,
// 0x1e34, its checksum in the last dword). Untyped storage, read through sGameData / sSaveData views (PS2 copies
// them with sGameData / sStoryData assignment): neither build has a static initialiser for it, and both block types
// have constructors (sPlayerName 0x40aef0). Defined in gameflow.cpp; no other unit uses it.
extern unsigned int LoadSaveDataBuffer[0x277c];
// gTheGameManager.m_pOverlayTextureManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG554488 is a view.
extern const char* g_unk0x53eecc;
extern const char* g_unk0x53eed0;

// gTheGameManager.m_pStoryManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfProfile is a view.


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
// FUN_004c1d30 (PS2 cNVRInterface::GetNVRSystem) returns the NVR interface, unk53648c.h cUnk0x5364c0.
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
// g_patchInit: patch.h (an sInitCObject).

// gTheGameManager.m_pSpecialCharManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544ac is a view.
// gTheGameManager.m_pFontManager: a Game Manager member / pointer (gamemanager.h, terrain.h); cGfG5544c4 is a view.
// 0x67a500 is window.h g_appState.m_destroyRequested.
// gTheGameManager.m_gameState: gamemanager.h.
// gTheGameManager.m_waiting: gamemanager.h.
// 10 front end sound files (0x53ed54), then 0x2e car builder model files (0x53ed7c; 0x4270a0).
extern const char* g_unk0x53ed54[10]; // followed in memory by DefaultCarNames (gamemanager.h): the original indexes past 10
inline cGfSaveSystem* GfSave()
{
	return &gTheGameManager;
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

// PS2 sInitSecondaryManager (cSecondaryManager::cSecondaryManager(sInitSecondaryManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitSecondaryManager : public sInitCObject {
	sInitSecondaryManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};
// Values of sInitRacerData::m_controlType (UNSURE-NAME: invented; named from behaviour in ChooseCars / SetRaceData:
// human player, computer racer, copy of another racer's car = time-attack ghost). Kept here: in gamemanager.h the three
// enumerators shift the G10 count of every unit that includes it (measured).
enum eRacerControl { tRacerControlHuman = 1, tRacerControlComputer = 2, tRacerControlCopy = 4 };


// VTABLE: LEGORACERS2 0x5304e0
class cSecondaryManager : public cObject {
public:
	static void RequestExitGame(); // 0x42a860 (PS2 cSecondaryManager::RequestExitGame)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSecondaryManager(sInitSecondaryManager* p_desc);
	void CheckGameIsNotRunningStraightOffCDCosThatWouldBeVeryNaughtyAccordingToLego(); // PS2 name (no PC body; return type not attested)
	void SetMemoryCardSlot(int p_slot); // PS2 name (no PC body; return type not attested)
	int IsYesNoSubMenuActive();
	int GetLastYesNoSubMenuResult();
	int FUN_00428bf0();                // ignores this
	class cLegoRacer* InformRaceHasFinished(); // ignores this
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
	int CalculateCheckSum(const void* p_data, int p_size); // PS2 signature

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
	cTextString* m_MCWarnString[3];     // 0x258 PS2 (PC lacks PS2's m_MemCardCheckOK / m_MemCardFoundSave before it)
	sDisplayMode m_unk0x264[0x32];    // 0x264
	int m_numAvailableScreenReses;                   // 0x4bc
	int m_cdCheckActive;                   // 0x4c0
	cTextString* m_pCDCheckStrings[2];                // 0x4c4
	eLanguageType m_keyboardLayoutLanguage; // 0x4cc PS2 m_KeyboardLayoutLanguage
	void* m_pLanguageStringsBuffer;   // 0x4d0
	void* m_pLanguageStrings[9];      // 0x4d4
	const wchar_t* GetButtonString(const sLegoControllerMappings& p_mappings, int p_button); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
public: // PS2-DECL block: PS2 method names; void placeholder where marked PS2-DECL: (UNSURE-SIG)
	void CopyDataToSaveToBuffer(); // PS2-DECL: cSecondaryManager::CopyDataToSaveToBuffer(); PC does the same job in FUN_00428540 (no separate PC body; return type not in the MW mangling, void kept - UNVERIFIED)
	void CopyLoadedDataFromBuffer(); // PS2-DECL: cSecondaryManager::CopyLoadedDataFromBuffer(); PC counterpart is FUN_004285a0 (returns int on PC: the load validity check; this PS2 declaration has no PC body)
	int GetNumberOfRacersForANormalRace(); // PS2-DECL: cSecondaryManager::GetNumberOfRacersForANormalRace(); PC counterpart is FUN_00428bf0 (int, 4/6/8 by detail level and /cars); no PC body under this name
	void SaveGame(); // PS2-DECL: cSecondaryManager::SaveGame(): absent from PC function list (PS2 only; no PC body, return type unknown)
	void BeginLoadGame(); // PS2-DECL: cSecondaryManager::BeginLoadGame(): PS2 maps it to 0x427470 (a stub-sized empty PC function, no named PC body)
};

// cCarDisplay's default constructor takes the unique-brick table at 0x74 of this object.
inline cCarDisplay::cCarDisplay() : m_unk0x04((char*) gTheGameManager.m_pSecondaryManager->m_pUniqueBlocksManager), m_count(0), m_newCar(0) {}

extern int UnlockableCars[2];
extern const char* DefaultCarNames[46];

#endif // GAMEFLOW_H
