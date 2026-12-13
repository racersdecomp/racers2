#include "speedconv.h"
#include "display.h"
#include "window.h"
#include "skeleton.h"
#include "frontend.h"
#include "unk53648c.h"
#include "vizshapes.h"
#include "attractmode.h"
#include "gamemgr.h"
#include "mousecursor.h"
#include "backdrop.h"
#include "textpair.h"
#include "cheatinput.h"
#include "carbuilderscreen.h"
#include "gameflow.h"
#include "fontset.h"
#include "battlemanager.h"

#include "gamestatics.h"
#include "startlights.h"
#include <stdio.h>
#include "display.h"
#include "filecat.h"
#include <string.h>
#include "factoryrefs.h"
#include "memmanager.h"
#include <new>

// ci-ui merge: gameflow.h views of other units' objects forward inline to the real classes.
#include "patch.h"
#include "unk463b60.h"
#include "gamenet.h"
#include "bonusgame.h"
#include "camerarig.h"
#include "minifig.h"
#include "objflags.h"
#include "profile.h"
#include "descinit.h"
#include "carbuilder.h"
#include "racemanager.h"
#include "gameprogress.h"
#include "hudgraphics.h"
#include "reverb.h"
#include "localisation.h"
#include "gfmenuc.h"
#include "gamemanager.h"


inline void IQuiteEnjoyedThatSoLetsDoItAgain() { gTheGameManager.m_pNetControl->IQuiteEnjoyedThatSoLetsDoItAgain(); }
inline void LetsGoNextRaceDriverTypePeople() { gTheGameManager.m_pNetControl->LetsGoNextRaceDriverTypePeople(); }
inline void ThatsItManGameOverManGameOver() { gTheGameManager.m_pNetControl->ThatsItManGameOverManGameOver(); }


// Compiler-generated static initialisers of this unit: 0x426d40/0x426d50 (2 pi, maths.h),
// 0x426d60/0x426d70 (NoName), 0x426d80/0x426d90 and 0x426db0/0x426dc0 (gamestatics.h),
// 0x426de0/0x426df0, 0x426e10/0x426e20, 0x426e40/0x426e50 (the sound names) and 0x426ef0/0x426f00.

// Secondaries.cpp .data (PS2 map + PC layout: the block follows Menu.cpp's strings and precedes this unit's
// initialiser strings; gtu1): first in this unit's .data, so defined before every function here.
// GLOBAL: LEGORACERS2 0x53ed54
const char* g_unk0x53ed54[10] = {
	"Game Data\\sounds\\front end\\Select.vag",
	"Game Data\\sounds\\front end\\Cancel.vag",
	"Game Data\\sounds\\front end\\Invalid.vag",
	"Game Data\\sounds\\front end\\Horizont.vag",
	"Game Data\\sounds\\voices\\special\\1LAUGH1.vag",
	"Game Data\\sounds\\front end\\Updown.vag",
	"Game Data\\sounds\\front end\\Rotate.vag",
	"Game Data\\sounds\\front end\\Newbrick.vag",
	"Game Data\\sounds\\front end\\Delete.vag",
	"Game Data\\sounds\\front end\\Cycle.vag",
};

// The car file table: 46 entries (Sandy 7, Arctic 8, Adventure 8, Mars 8, CarCraze 14 and the bonus car); the
// first eight are the default players' cars. A table of eight read past its end for the other cars.
// GLOBAL: LEGORACERS2 0x53ed7c
const char* DefaultCarNames[46] = {
	"Game Data\\Car Builder\\Sandy\\Police car.ccd",
	"Game Data\\Car Builder\\Sandy\\Beach Buggy.ccd",
	"Game Data\\Car Builder\\Sandy\\CG4x4.ccd",
	"Game Data\\Car Builder\\Sandy\\Dump Truck.ccd",
	"Game Data\\Car Builder\\Sandy\\Fire Truck.ccd",
	"Game Data\\Car Builder\\Sandy\\Post Van.ccd",
	"Game Data\\Car Builder\\Sandy\\Digger.ccd",
	"Game Data\\Car Builder\\Arctic\\Snow buggy.ccd",
	"Game Data\\Car Builder\\Arctic\\Polar Scout.ccd",
	"Game Data\\Car Builder\\Arctic\\Small skidoo.ccd",
	"Game Data\\Car Builder\\Arctic\\Mid skidoo.ccd",
	"Game Data\\Car Builder\\Arctic\\Outpost Vehicle.ccd",
	"Game Data\\Car Builder\\Arctic\\Snow Plough.ccd",
	"Game Data\\Car Builder\\Arctic\\Arm Vehicle.ccd",
	"Game Data\\Car Builder\\Arctic\\Arctic surfer.ccd",
	"Game Data\\Car Builder\\Adventure\\Bugatti.ccd",
	"Game Data\\Car Builder\\Adventure\\Brown Pickup.ccd",
	"Game Data\\Car Builder\\Adventure\\Dino Catcher.ccd",
	"Game Data\\Car Builder\\Adventure\\Jeep.ccd",
	"Game Data\\Car Builder\\Adventure\\Cat Truck.ccd",
	"Game Data\\Car Builder\\Adventure\\Dino Chase Car.ccd",
	"Game Data\\Car Builder\\Adventure\\Truck.ccd",
	"Game Data\\Car Builder\\Adventure\\TriTruck.ccd",
	"Game Data\\Car Builder\\Mars\\ATV.ccd",
	"Game Data\\Car Builder\\Mars\\Buggy1.ccd",
	"Game Data\\Car Builder\\Mars\\Buggy2.ccd",
	"Game Data\\Car Builder\\Mars\\Hover1.ccd",
	"Game Data\\Car Builder\\Mars\\Hover2.ccd",
	"Game Data\\Car Builder\\Mars\\Hover3.ccd",
	"Game Data\\Car Builder\\Mars\\Moon Rover.ccd",
	"Game Data\\Car Builder\\Mars\\Moon Rover2.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax1.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax2.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax3.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax4.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax5.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax6.ccd",
	"Game Data\\Car Builder\\CarCraze\\Rocket Racer.ccd",
	"Game Data\\Car Builder\\CarCraze\\Chill.ccd",
	"Game Data\\Car Builder\\CarCraze\\Duster.ccd",
	"Game Data\\Car Builder\\CarCraze\\Freeze.ccd",
	"Game Data\\Car Builder\\CarCraze\\Ghost.ccd",
	"Game Data\\Car Builder\\CarCraze\\Lightor.ccd",
	"Game Data\\Car Builder\\CarCraze\\Snake.ccd",
	"Game Data\\Car Builder\\CarCraze\\Warrior.ccd",
	"Game Data\\Car Builder\\Sandy\\Bonus Car.ccd"
};

// 0x53ee34 / 0x53ee48 follow the 0x53ed54 / 0x53ed7c string tables in .data (gameflow's loop ends at 0x53ee34).
// GLOBAL: LEGORACERS2 0x53ee34
int NumCarsPerWorld[5] = { 7, 8, 7, 8, 6 };

// GLOBAL: LEGORACERS2 0x53ee48
int FirstCarsPerWorld[5] = { 0, 7, 16, 23, 31 };


// GLOBAL: LEGORACERS2 0x53ee5c
int g_unk0x53ee5c[2] = {15, 37};

// PS2: NumUnlockableCars (4 B, Secondaries.cpp) at 0x53ee64, then DefaultNumberOfLapsPerTrack (100 B, Secondaries.cpp)
// at 0x53ee68 (ps2db objs; the 100 bytes match the PS2 object uniquely).
// GLOBAL: LEGORACERS2 0x53ee64
int NumUnlockableCars = 2;

// GLOBAL: LEGORACERS2 0x53ee68
int DefaultNumberOfLapsPerTrack[25] = { 2, 3, 3, 3, 0, 2, 3, 3, 3, 2, 3, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 3, 4, 3 };

// GLOBAL: LEGORACERS2 0x53eecc
const char* g_unk0x53eecc = "Saved Games";

// GLOBAL: LEGORACERS2 0x53eed0
const char* g_unk0x53eed0 = "GameSave";

// The names of the front end sounds (0x561a40 - 0x561b2f): "SecSoundSelect" ...
// GLOBAL: LEGORACERS2 0x561a40
static String24 g_secSounds[10] = {
	String24("SecSoundSelect"), String24("SecSoundCancel"), String24("SecSoundInvalid"),
	String24("SecSoundLeftRight"), String24("SecSoundCheatActivated"), String24("SecSoundUpDown"),
	String24("SecSoundRotate"), String24("SecSoundNewBrick"), String24("SecSoundDelete"),
	String24("SecSoundCycle")
};

struct sGfHalves {
	sGfHalves() : m_a(0.5f), m_b(0.5f) {}
	float m_a;
	float m_b;
};

// GLOBAL: LEGORACERS2 0x561b30
static sGfHalves g_unkHalves;

// GLOBAL: LEGORACERS2 0x561b60
sGfSaveBuf LoadSaveDataBuffer;

// GLOBAL: LEGORACERS2 0x56b950
int pNVRResource;

// FUNCTION: LEGORACERS2 0x426f20
cSecondaryManager::cSecondaryManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_secState(tSSSleep), m_loadSaveState(tSecLSInactive), m_bootState(tSecBSInactive), m_frontEndStarted(0), m_pUniqueBlocksManager(0),
	  m_pControls(0), m_pMouseControl(0), m_miniFigKey(-1), m_ambLightKey(-1), m_pMiniFig(0), m_pAmbLight(0),
	  m_pCheatDetector(0), m_loadSaveAborted(0), m_memoryCardSlot(1), m_formatAskCounter(0), m_interrogateCounter(0), m_newFileCreated(0),
	  m_memCard1NotPresent(0), m_numAvailableScreenReses(0), m_cdCheckActive(0), m_keyboardLayoutLanguage(tLanguageEnglish), m_pLanguageStringsBuffer(0)
{
	int i;
	for (i = 0; i < 0x2e; i++) {
		m_pCarCreationData[i] = 0;
	}

	for (i = 0; i < 3; i++) {
		m_pCamera3D[i] = 0;
		m_camera3DKey[i] = -1;
	}

	for (i = 0; i < 3; i++) {
		m_pDirLight[i] = 0;
		m_dirLightKey[i] = -1;
	}

	for (i = 0; i < 10; i++) {
		m_pSounds[i] = 0;
	}

	m_videoName.m_name[0] = 0;
	for (i = 0; i < 3; i++) {
		m_memCardCheckOK[i] = 0;
	}

	for (i = 0; i < 2; i++) {
		m_pCDCheckStrings[i] = 0;
	}

	for (i = 0; i < 9; i++) {
		m_pLanguageStrings[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x427070
// cSecondaryManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x427090
cSecondaryManager::~cSecondaryManager()
{
}

// FUNCTION: LEGORACERS2 0x4270a0
void cSecondaryManager::InitialiseObject()
{
	cObject::InitialiseObject();
	FindKeyboardLayoutType();
	FindAndStoreAvailableScreenReses();

	if (cApplication::GetApp()->IsNTSCBuild()) {
		if (pNVRResource == 0) {
			pNVRResource = ((cGfDisc*) FUN_004c1d30())->CreateResource("BASLUS-", "20042", "LEGO_RC2", 0x9df0, 0xc, "LEGO RACERS 2");
		}
	}
	else if (pNVRResource == 0) {
		pNVRResource = ((cGfDisc*) FUN_004c1d30())->CreateResource("BESLES-", "50443", "LEGO_RC2", 0x9df0, 0xc, "LEGO RACERS 2");
	}

	m_pControls = new cGfInput;
	m_pControls->Initialise();

	m_pMouseControl = new cGfObj7c;
	m_pMouseControl->Initialise();

	sInitCObject camHead(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888));
	sGmCameraDesc desc(camHead, sViewport(0, 0, 0, 0), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), Vector(0.0f, 0.0f, 0.0f), 0, 0, 0, 0, 1, 0.01f);
	m_pCamera = new cCamera((sCameraDesc*) &desc);
	m_pCamera->InitialiseObject();
	cObjectControl* flags = &m_pCamera->m_flags;
	flags->NoAutoDelete = 1;
	m_pCamera->m_bViewObjects = 0;

	for (int i = 0; i < 0x2e; i++) {
		m_pCarCreationData[i] = (sBrickCreationWrapper*) cMemorySystem::GetMemorySys()->GetMemory(sizeof(sBrickCreationWrapper), "Secondaries CCD Store");
		cBrickManager::LoadInCarCreationData(sFileName(g_unk0x53ed54[i + 10]), m_pCarCreationData[i]);
	}

	m_pCharacterBuilder = new cCharacterBuilderManager;
	m_pCarBuilder = new cGfScreen6c;

	m_pBackGroundManager = new cGfMenuA;
	m_pBackGroundManager->Initialise();

	m_pMenuBoxManager = new cMenuBoxManager;
	m_pMenuBoxManager->Initialise();

	m_pCircularThing = new cCircularThing;
	m_pCircularThing->Initialise();

	m_pMessageBox = new cGfMenuD;
	m_pMessageBox->Initialise();

	m_pCheatDetector = new cGfMenuE;
	m_pCheatDetector->Initialise();
	FUN_00429400();
}

// FUNCTION: LEGORACERS2 0x427480
void cSecondaryManager::ShutDownObject()
{
	int i;

	if (m_pUniqueBlocksManager) {
		m_pUniqueBlocksManager->ShutDownObject();
		delete m_pUniqueBlocksManager;
		m_pUniqueBlocksManager = 0;
	}

	for (i = 2; i >= 0; i--) {
		if (m_pDirLight[i]) {
			m_pDirLight[i]->ShutDownObject();
			delete m_pDirLight[i];
			m_pDirLight[i] = 0;
		}
	}

	if (m_pAmbLight) {
		m_pAmbLight->ShutDownObject();
		delete m_pAmbLight;
		m_pAmbLight = 0;
	}

	if (m_pMiniFig) {
		m_pMiniFig->ShutDownObject();
		delete m_pMiniFig;
		m_pMiniFig = 0;
	}

	for (i = 2; i >= 0; i--) {
		if (m_pCamera3D[i]) {
			m_pCamera3D[i]->ShutDownObject();
			delete m_pCamera3D[i];
			m_pCamera3D[i] = 0;
		}
	}

	if (m_pCheatDetector) {
		delete m_pCheatDetector;
		m_pCheatDetector = 0;
	}

	m_pMessageBox->End();
	delete m_pMessageBox;
	m_pMessageBox = 0;

	m_pCircularThing->ShutDown();
	if (m_pCircularThing) {
		delete m_pCircularThing;
	}
	m_pCircularThing = 0;

	m_pMenuBoxManager->ShutDown();
	delete m_pMenuBoxManager;
	m_pMenuBoxManager = 0;

	m_pBackGroundManager->ShutDown();
	if (m_pBackGroundManager) {
		delete m_pBackGroundManager;
	}
	cGfScreen6c* screen6c = m_pCarBuilder;
	m_pBackGroundManager = 0;
	if (screen6c) {
		delete screen6c; // ~cCarBuilderManager (0x467b80)
	}

	delete m_pCharacterBuilder;

	for (i = 0x2d; i >= 0; i--) {
		if (m_pCarCreationData[i]) {
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_pCarCreationData[i]);
			m_pCarCreationData[i] = 0;
		}
	}

	m_pCamera->ShutDownObject();
	if (m_pCamera) {
		delete m_pCamera;
	}

	if (m_pMouseControl) {
		m_pMouseControl->ShutDown();
		if (m_pMouseControl) {
			delete m_pMouseControl;
		}
		m_pMouseControl = 0;
	}

	if (m_pControls) {
		m_pControls->ShutDown();
		if (m_pControls) {
			delete m_pControls;
		}
		m_pControls = 0;
	}

	if (pNVRResource) {
		((cGfDisc*) FUN_004c1d30())->DestroyResource(pNVRResource);
		pNVRResource = 0;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4276e0
void cSecondaryManager::LoadSounds(int p_loadAll)
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	for (int i = 0; i < 10; i++) {
		if (p_loadAll == 0 && i >= 5 && i <= 9) {
			m_pSounds[i] = 0;
		}
		else {
			sFileName file(g_unk0x53ed54[i]);
			sInitSoundEffect desc(g_secSounds[i], file, m_name, 0);
			desc.m_unk0x114 = 1;
			sound->SfxAddSound((sInitSoundEffect*) &desc, this, 0);
			m_pSounds[i] = sound->SfxGetSound(this, &g_secSounds[i]);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4278d0
void cSecondaryManager::RemoveSounds()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	for (int i = 9; i >= 0; i--) {
		if (m_pSounds[i]) {
			sound->SfxRemoveSound(m_pSounds[i]);
			m_pSounds[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x427910
void cSecondaryManager::SetSoundSettings()
{
	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	float volume = ((sGfSettings*) gpGameData)->m_unk0x9c;
	sound->MasterSetVolume(volume, volume);

	sound = cSoundInterface::GetSoundSystem(1);
	float cdVolume = ((sGfSettings*) gpGameData)->m_unk0x98;
	sound->CdSetVol(cdVolume, cdVolume);
}

// FUNCTION: LEGORACERS2 0x427970
void cSecondaryManager::SetSoundQuality()
{
	int mode = ((sGfSettings*) gpGameData)->m_unk0xa0;
	if (FUN_004b4a60("/nosfx")) {
		mode = 3;
	}

	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	sound->SetQuality(mode);
}

// FUNCTION: LEGORACERS2 0x4279b0
void cSecondaryManager::Begin()
{
	if (gTheGameManager.m_bootVideosPlayed == 0) {
		if (DoCDCheck(0)) {
			GfSave()->PlayBootVideos();
		}
		else {
			m_secState = tSSBoot;
			LoadStuffNeededForCDCheck();
			return;
		}
	}

	m_secState = tSSInit;
	if (m_bootState == tSecBSInactive) {
		m_bootState = tSecBSPS2Init;
	}
}

// FUNCTION: LEGORACERS2 0x427a00
int cSecondaryManager::UpdateObject(float p_time)
{
	if (m_secState == tSSSleep) {
		return 0;
	}

	int result = 1;
	m_pControls->ReadSecondaryControllerData(-1);
	m_pMouseControl->Update(m_pControls->MouseControlData);
	if (m_pControls->AnyControllerActivity()) {
		gTheGameManager.m_pDemoManager->ResetTimer();
	}

	switch (m_secState) {
	case tSSInit:
		if (m_videoName.m_name[0] != 0) {
			m_secState = tSSVideo;
		}
		else {
			StartFrontEnd(-1);
			if (gTheGameManager.m_pNetControl->m_mode != 3) {
				RestartMenu();
			}
			else {
				eMenuType message = tMenuMainMenu;
				if (m_bootState == tSecBSPS2Init) {
					int unused;
					if (cApplication::GetApp()->IsNTSCBuild() == 0 && GfSave()->FUN_0040a540(0, &unused) == 0) {
						message = tMenuLanguage;
					}

					m_bootState = tSecBSFinished;
				}

				StartMenu(message);
				if (message == tMenuBootCheckSpace) {
					CheckMemCardSpace();
				}
			}
		}
		break;
	case tSSBoot:
		if (DoCDCheck(1)) {
			GfSave()->PlayBootVideos();
			DestroyStuffNeededForCDCheck();
			m_secState = tSSSleep;
			Begin();
		}
		break;
	case tSSMenu:
		UpdateMenu(0, p_time);
		break;
	case tSSLoad:
	case tSSSave:
	case tSSCheckSpace:
		UpdateLoadSave(p_time);
		break;
	case tSSCharacterBuilder: {
		int answer = m_pCharacterBuilder->Update(p_time, (cSecondaryControls*) m_pControls);
		if (answer) {
			m_pCharacterBuilder->End();
			if (((sGfRace*) gpRaceData)->m_adventureMode) {
				if (answer == -1) {
					RestartMenu();
				}
				else {
					StartCarBuilder(~((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_activePlayers & 1, ((sGfRace*) gpRaceData)->m_worldID);
				}
			}
			else {
				RestartMenu();
			}
		}
		break;
	}
	case tSSCarBuilder: {
		cGfScreen6c* screen = m_pCarBuilder;
		int answer = screen->Update(p_time, m_pControls);
		if (answer == 1) {
			m_pCarBuilder->End();
			if (((sGfRace*) gpRaceData)->m_adventureMode) {
				cGfMenuF* menu = ((cGfMenuF*) gTheGameManager.m_pMenuManager);
				if (((sGfRace*) gpRaceData)->m_gameType == tGameTypeSplitScreen && (~menu->m_activePlayers & 1) == 0) {
					if (((sGfRace*) gpRaceData)->m_worldID == 0) {
						menu->SetNextActivePlayers(2);
						StartMenu(tMenuEnterName);
					}
					else {
						StartCarBuilder(1, ((sGfRace*) gpRaceData)->m_worldID);
					}
				}
				else {
					gTheGameManager.m_pStoryManager->NotifySecondariesHaveFinished();
					menu->ClearMenuStack();
					FinishFrontEnd(1);
					m_secState = tSSSleep;
				}
			}
			else {
				RestartMenu();
			}
		}
		else if (answer == 2) {
			m_pCarBuilder->End();
			if (((sGfRace*) gpRaceData)->m_adventureMode) {
				StartCharacterBuilder(~((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_activePlayers & 1);
			}
			else {
				RestartMenu();
			}
		}
		break;
	}
	case tSSVideo: {
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		if (sound->IsSuspended() == 0) {
			sound->Suspend();
		}

		GetVideoPlayer()->PlayVideo(m_videoName.m_name, 1);
		sound->Restore();
		FUN_inline_GetFrameTimer()->ResetTimer(0);
		if (((sGfRace*) gpRaceData)->m_adventureMode) {
			m_videoName.m_name[0] = 0;
			int slot = ((sGfRace*) gpRaceData)->m_worldID;
			if (*(int*) gTheGameManager.m_pStoryManager->GetCarCreationData(0, slot) == 0) {
				StartFrontEnd(((sGfRace*) gpRaceData)->m_worldID);
				StartCarBuilder(0, ((sGfRace*) gpRaceData)->m_worldID);
			}
			else {
				gTheGameManager.m_pStoryManager->NotifySecondariesHaveFinished();
				m_secState = tSSSleep;
			}
		}
		break;
	}
	case tSSSleep:
		result = 0;
		break;
	default:
		result = 0;
	}

	m_pBackGroundManager->Update(p_time);
	return result;
}

// FUNCTION: LEGORACERS2 0x427d90
void cSecondaryManager::StartMenu(eMenuType p_menu)
{
	m_secState = tSSMenu;
	((cGfMenuF*) gTheGameManager.m_pMenuManager)->StartMenu(p_menu, tMenuControlSecondaries);
	m_pBackGroundManager->SetMode(2);
	m_pMenuBoxManager->SwitchOnOff(1);
	m_pCircularThing->SwitchOnOff(1);
	m_pCheatDetector->Clear();
}

// FUNCTION: LEGORACERS2 0x427df0
void cSecondaryManager::RestartMenu()
{
	m_secState = tSSMenu;
	((cGfMenuF*) gTheGameManager.m_pMenuManager)->RestartMenu(tMenuControlSecondaries, tMenuTypeInvalid);
	m_pBackGroundManager->SetMode(2);
	m_pMenuBoxManager->SwitchOnOff(1);
	m_pCircularThing->SwitchOnOff(1);
}

// FUNCTION: LEGORACERS2 0x427e40
void cSecondaryManager::StartYesNoSubMenu(const sVec2& p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
{
	m_secState = tSSMenu;
	((cGfMenuF*) gTheGameManager.m_pMenuManager)->StartYesNoSubMenu(p_a, p_b, p_c, p_d, p_e, p_f);
	m_pMenuBoxManager->SwitchOnOff(1);
}

// FUNCTION: LEGORACERS2 0x427e90
int cSecondaryManager::IsYesNoSubMenuActive()
{
	return ((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_yesNoSubMenuActive;
}

// FUNCTION: LEGORACERS2 0x427ea0
int cSecondaryManager::GetLastYesNoSubMenuResult()
{
	return ((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_lastYesNoMenuResult;
}

// FUNCTION: LEGORACERS2 0x427eb0
void cSecondaryManager::UpdateMenu(sEdgeControlData* p_a, float p_time)
{
	cGfInput* input = 0;
	if (p_a == 0) {
		if (g_unk0x679fe0) {
			m_pControls->ReadSecondaryControllerData(-1);
		}

		input = m_pControls;
		if (input) {
			m_pCheatDetector->Update(input);
		}
	}

	int idle = 0;
	cGfMenuF* menu = (cGfMenuF*) gTheGameManager.m_pMenuManager;
	switch (menu->UpdateMenu(p_time, tMenuControlSecondaries, p_a, input)) {
	case tMenuReturnRace:
		StartTheRace(0);
		break;
	case tMenuReturnCharacterBuilder:
		StartCharacterBuilder(~((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_activePlayers & 1);
		break;
	case tMenuReturnCarBuilder:
		StartCarBuilder(~((cGfMenuF*) gTheGameManager.m_pMenuManager)->m_activePlayers & 1, ((sGfRace*) gpRaceData)->m_worldID);
		break;
	case tMenuReturnAdventure:
		if (m_frontEndStarted) {
			FinishFrontEnd(1);
		}

		m_secState = tSSSleep;
		gTheGameManager.m_pStoryManager->NotifySecondariesHaveFinished();
		break;
	case tMenuReturnExitGame:
		cSecondaryManager::RequestExitGame();
		break;
	case tMenuReturnChosenLanguage:
		CheckMemCardSpace();
		break;
	case tMenuReturnResume:
		if (g_unk0x679fe0) {
			gPauseMode.UnpauseGame(1);
		}

		idle = 1;
		break;
	case tMenuReturnRestart:
		if (g_unk0x679fe0) {
			gPauseMode.UnpauseGame(0);
		}

		if (gTheGameManager.m_pNetControl->m_mode != 3) {
			IQuiteEnjoyedThatSoLetsDoItAgain();
		}
		else if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeBattle) {
			gTheGameManager.m_pBattleManager->RestartBattle();
		}
		else if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeBonusGame) {
			gTheGameManager.m_pBonusGameManager->Restart();
		}
		else {
			((cGfG554474*) gTheGameManager.m_pRaceManager)->RestartRace(0);
		}

		idle = 1;
		break;
	case tMenuReturnNextRace:
		if (g_unk0x679fe0) {
			gPauseMode.UnpauseGame(0);
		}

		if (((sGfRace*) gpRaceData)->m_adventureMode != 0) {
			if (cGameManager::GetGameState() == tGSRace) {
				((cGfG554474*) gTheGameManager.m_pRaceManager)->QuitRace(0);
			}
			else if (cGameManager::GetGameState() == tGSBonus) {
				gTheGameManager.m_pBonusGameManager->QuitBonus(0);
			}
		}
		else if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeLeague) {
			if (gTheGameManager.m_pNetControl->m_mode != 3) {
				LetsGoNextRaceDriverTypePeople();
			}
			else {
				sGfRace* race = ((sGfRace*) gpRaceData);
				int index = race->m_unk0x1a70;
				((cGfG554474*) gTheGameManager.m_pRaceManager)->NextRace(race->m_unk0x1a78[index], race->m_unk0x1aa0[index],
									race->m_unk0x1ac8[index]);
			}
		}

		idle = 1;
		break;
	case tMenuReturnExplore:
		GfFoyer()->m_unk0xe8 = 1;
		if (cGameManager::GetGameState() == tGSFoyer) {
			GfFoyer()->QuitFoyer();
		}
		else if (cGameManager::GetGameState() == tGSRace) {
			((cGfG554474*) gTheGameManager.m_pRaceManager)->QuitRace(0);
		}
		else if (cGameManager::GetGameState() == tGSBonus) {
			gTheGameManager.m_pBonusGameManager->QuitBonus(0);
		}

		idle = 1;
		break;
	case tMenuReturnBonusAwarded:
		gTheGameManager.m_pBonusGameManager->CheckForNewRecordTime();
		idle = 1;
		break;
	case tMenuReturnReplay:
		if (g_unk0x679fe0) {
			gPauseMode.UnpauseGame(0);
		}

		((cGfG554474*) gTheGameManager.m_pRaceManager)->RestartRace(1);
		idle = 1;
		break;
	case tMenuReturnQuit: {
		if (g_unk0x679fe0) {
			gPauseMode.UnpauseGame(0);
		}

		eGameStateType mode = cGameManager::GetGameState();
		if (gTheGameManager.m_pNetControl->m_mode != 3) {
			ThatsItManGameOverManGameOver();
		}
		else if (mode == tGSBattle) {
			gTheGameManager.m_pBattleManager->QuitBattle();
		}
		else if (mode == tGSRace) {
			((cGfG554474*) gTheGameManager.m_pRaceManager)->QuitRace(1);
		}
		else if (mode == tGSFoyer) {
			GfFoyer()->QuitFoyer();
		}
		else if (mode == tGSBonus) {
			gTheGameManager.m_pBonusGameManager->QuitBonus(1);
		}

		idle = 1;
		break;
	}
	case tMenuReturnFinished:
		idle = 1;
		break;
	}

	if (idle) {
		m_secState = tSSSleep;
	}

	if (m_secState != tSSMenu && m_secState != tSSLoad && m_secState != tSSSave && m_secState != tSSCheckSpace) {
		m_pBackGroundManager->SetMode(0);
		m_pMenuBoxManager->SwitchOnOff(0);
		m_pCircularThing->SwitchOnOff(0);
	}

	m_pMenuBoxManager->Update(p_time);
	m_pCircularThing->Update(p_time);
}

// FUNCTION: LEGORACERS2 0x428270
void cSecondaryManager::UpdateLoadSave(float p_time)
{
	switch (m_loadSaveState) {
	case tSecLSFinish: {
		for (int i = 0; i < 3; i++) {
			cTextString* text = (cTextString*) m_memCardCheckOK[i];
			if (text) {
				text->Free();
				m_memCardCheckOK[i] = 0;
			}
		}

		if (m_secState == tSSCheckSpace) {
			m_pMessageBox->End();
			StartMenu(tMenuMainMenu);
		}
		else {
			if (g_unk0x679fe0) {
				m_pControls->ReadSecondaryControllerData(-1);
			}

			if (m_loadSaveAborted != 0 || m_pControls->AnyControllerActivity()) {
				if (m_loadSaveSuccess != 0) {
					if (m_secState == tSSLoad) {
						if (((sGfRace*) gpRaceData)->m_adventureMode != 0) {
							gTheGameManager.m_pStoryManager->StartLoadedAdventure();
						}
						else {
							SetUpStuffAfterLoadingGameData();
						}
					}
					else {
						int value = ((sGfSettings*) gpGameData)->m_language;
						GfSave()->FUN_0040a540(1, &value);
					}
				}

				((cGfMenuF*) gTheGameManager.m_pMenuManager)->NotifyLoadSaveHasFinished(m_loadSaveSuccess);
				m_pMessageBox->End();
				m_secState = tSSMenu;
			}
		}
		break;
	}
	case tSecLSBegin: {
		int message;
		if (m_secState == tSSLoad) {
			m_loadSaveSuccess = FUN_00429400();
			m_loadSaveState = tSecLSFinish;
			message = m_loadSaveSuccess ? 0x115 : 0x116;
		}
		else {
			FUN_00428540();
			sFileName path;
			GfSave()->FUN_0040a7d0(path.m_name, 0);
			strcat(path.m_name, "\\");
			strcat(path.m_name, g_unk0x53eecc);
			CreateDirectoryA(path.m_name, 0);
			strcat(path.m_name, "\\");
			strcat(path.m_name, g_unk0x53eed0);
			cFile file(path.m_name, tFileWrite, 0);
			m_loadSaveSuccess = file.Write(&LoadSaveDataBuffer, 0x9df0);
			file.CloseFile();
			cGfAppView* app = (cGfAppView*) cApplication::GetApp();
			cGfAppView* app2 = (cGfAppView*) cApplication::GetApp();
			app2->SetDisplayMode(app->GetDisplayMode(1));
			m_loadSaveState = tSecLSFinish;
			message = m_loadSaveSuccess ? 0x118 : 0x119;
		}

		m_pMessageBox->Begin(message, *((sVec2*) &g_unkHalves), 0.8f);
		break;
	}
	}

	m_pMenuBoxManager->Update(p_time);
}

// FUNCTION: LEGORACERS2 0x428540
void cSecondaryManager::FUN_00428540()
{
	char* save = (char*) gTheGameManager.m_pStoryManager;
	*(sGfBlockA*) &LoadSaveDataBuffer = *(sGfBlockA*) ((sGfSettings*) gpGameData);
	g_unk0x569b1c = *(sGfBlockB*) (save + 0x1e34);
	g_unk0x569b18 = CalculateCheckSum((unsigned char*) &LoadSaveDataBuffer, 0x7fb8);
	g_unk0x56b94c = CalculateCheckSum((unsigned char*) &g_unk0x569b1c, 0x1e30);
}

// FUNCTION: LEGORACERS2 0x4285a0
int cSecondaryManager::FUN_004285a0()
{
	if (g_unk0x569b14 != 0xf00cf00c) {
		return 0;
	}

	if (g_unk0x569b18 != CalculateCheckSum((unsigned char*) &LoadSaveDataBuffer, 0x7fb8)) {
		return 0;
	}

	*(sGfBlockA*) ((sGfSettings*) gpGameData) = *(sGfBlockA*) &LoadSaveDataBuffer;
	if (g_unk0x56b94c != CalculateCheckSum((unsigned char*) &g_unk0x569b1c, 0x1e30)) {
		return 0;
	}

	return gTheGameManager.m_pStoryManager->NewStoryWorldAvailable((const sSaveData*) &g_unk0x569b1c);
}

// FUNCTION: LEGORACERS2 0x428620
int cSecondaryManager::CalculateCheckSum(unsigned char* p_data, int p_size)
{
	int sum = 0;
	unsigned char* cursor = p_data;
	for (int i = p_size - 1; i > 0; i--) {
		sum += cursor[0] * cursor[1];
		cursor++;
	}

	return sum;
}

// FUNCTION: LEGORACERS2 0x428650
void cSecondaryManager::SetRaceData()
{
	int humans;
	int i;
	if (FUN_004b4a60("/foyer")) {
		((sGfRace*) gpRaceData)->m_raceType = tRaceTypeFoyer;
		GfFoyer()->m_unk0xe8 = 0;
	}

	if (FUN_004b4a60("/explore")) {
		((sGfRace*) gpRaceData)->m_raceType = tRaceTypeFoyer;
		GfFoyer()->m_unk0xe8 = 1;
	}

	if (((sGfRace*) gpRaceData)->m_gameType == tGameTypeSplitScreen) {
		((sGfRace*) gpRaceData)->m_unk0x18 = 2;
		humans = 2;
	}
	else {
		switch (((sGfRace*) gpRaceData)->m_raceType) {
		case tRaceTypeBonusGame:
			humans = 1;
			((sGfRace*) gpRaceData)->m_unk0x18 = GetNumberOfRacers(((sGfRace*) gpRaceData)->m_worldID);
			break;
		case tRaceTypeFoyer:
			((sGfRace*) gpRaceData)->m_unk0x18 = 1;
			humans = 1;
			break;
		case tRaceTypeAdventureRace:
			if (((sGfRace*) gpRaceData)->m_worldID != 0 && ((sGfRace*) gpRaceData)->m_trackID != 5) {
				((sGfRace*) gpRaceData)->m_unk0x18 = FUN_00428bf0();
				humans = 1;
				break;
			}
			// fall through
		case tRaceTypeTimeAttack:
			((sGfRace*) gpRaceData)->m_unk0x18 = 2;
			humans = 1;
			break;
		case tRaceTypeDemo:
			((sGfRace*) gpRaceData)->m_unk0x18 = 8;
			humans = 0;
			break;
		default:
			if (((sGfRace*) gpRaceData)->m_gameType != tGameTypeNetwork) {
				((sGfRace*) gpRaceData)->m_unk0x18 = FUN_00428bf0();
			}

			humans = 1;
			if (FUN_004b4a60("/racers")) {
				((sGfRace*) gpRaceData)->m_unk0x18 = FUN_004b4b30("/racers");
			}
		}
	}

	if (((sGfRace*) gpRaceData)->m_gameType != tGameTypeNetwork) {
		switch (((sGfRace*) gpRaceData)->m_raceType) {
		case tRaceTypeTimeAttack:
			((sGfRace*) gpRaceData)->m_numberOfLaps = 999;
			break;
		case tRaceTypeDemo:
			((sGfRace*) gpRaceData)->m_numberOfLaps = 1;
			break;
		case tRaceTypeAdventureRace:
			((sGfRace*) gpRaceData)->m_numberOfLaps = DefaultNumberOfLapsPerTrack[((sGfRace*) gpRaceData)->m_worldID * 5 + ((sGfRace*) gpRaceData)->m_trackID - 1];
			break;
		case tRaceTypeArcade:
		case tRaceTypeQuickRace:
			((sGfRace*) gpRaceData)->m_numberOfLaps =
				*(int*) ((char*) ((sGfSettings*) gpGameData) + ((((sGfRace*) gpRaceData)->m_worldID + 2) * 5 + ((sGfRace*) gpRaceData)->m_trackID) * 4);
			break;
		case tRaceTypeLeague:
			((sGfRace*) gpRaceData)->m_numberOfLaps = ((sGfRace*) gpRaceData)->m_unk0x1ac8[((sGfRace*) gpRaceData)->m_unk0x1a70];
			break;
		}
	}

	if (((sGfRace*) gpRaceData)->m_gameType != tGameTypeNetwork) {
		switch (((sGfRace*) gpRaceData)->m_raceType) {
		case tRaceTypeBattle:
		case tRaceTypeBonusGame:
		case tRaceTypeTimeAttack:
		case tRaceTypeFoyer:
			((sGfRace*) gpRaceData)->m_catchUp = 0;
			break;
		default:
			((sGfRace*) gpRaceData)->m_catchUp = ((sGfSettings*) gpGameData)->m_unk0xa4;
		}
	}

	if (((sGfRace*) gpRaceData)->m_gameType != tGameTypeNetwork) {
		for (i = 0; i < humans; i++) {
			GfPlayer(i)->m_type = 1;
			GfPlayer(i)->m_unk0x08 = 1;
			GfPlayer(i)->m_unk0x18 = 0;
			if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeTimeAttack) {
				GfPlayer(i)->m_unk0x18 = 9;
			}
		}

		for (; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
			if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeTimeAttack) {
				GfPlayer(i)->m_type = 4;
				GfPlayer(i)->m_unk0x18 = 0x10;
			}
			else {
				GfPlayer(i)->m_type = 2;
				GfPlayer(i)->m_unk0x18 = 0;
			}

			switch (((sGfRace*) gpRaceData)->m_raceType) {
			case tRaceTypeBonusGame:
				GfPlayer(i)->m_unk0x08 = 3;
				break;
			case tRaceTypeAdventureRace: {
				int kind = 1;
				if (((sGfRace*) gpRaceData)->m_trackID == 5) {
					switch (((sGfRace*) gpRaceData)->m_worldID) {
					case 1:
						kind = 4;
						break;
					case 2:
						kind = 5;
						break;
					case 3:
						kind = 2;
						break;
					case 4:
						kind = 6;
						break;
					}
				}
				GfPlayer(i)->m_unk0x08 = kind;
				break;
			}
			default:
				GfPlayer(i)->m_unk0x08 = 1;
			}
		}
	}

	int pad = 0;
	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		if (GfPlayer(i)->m_type == 1 && pad < 2) {
			GfPlayer(i)->m_unk0x1c = gpGameData->m_unk0xa8[pad];
			gpGameData->m_controllerMappings[pad].MapController((cControlSink*) gTheGameManager.m_pControllers[i]);
			pad++;
		}
		else {
			GfPlayer(i)->m_unk0x1c = 0;
		}
	}

	if (((sGfRace*) gpRaceData)->m_gameType == tGameTypeSplitScreen) {
		((sGfRace*) gpRaceData)->m_viewportSetup = ((sGfSettings*) gpGameData)->m_viewportSetup;
	}
	else {
		((sGfRace*) gpRaceData)->m_viewportSetup = tViewportSingle;
	}

	ChooseCars();
	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		int index = GfPlayer(i)->m_car.m_chassis;
		if (GfPlayer(i)->m_car.m_version < 3) {
			index = 0;
		}

		GfPlayer(i)->m_unk0x320 = &g_gfTable570e08[index];
	}

	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		sGfPlayer* player = GfPlayer(i);
		if (player->m_type == 1) {
			if (((sGfRace*) gpRaceData)->m_adventureMode != 0) {
				cCarUpgradeAwards* sub = &gTheGameManager.m_pStoryManager->m_medals;
				player->m_unk0x334[1] = sub->GetUpgradeValue(0);
				player->m_unk0x334[2] = sub->GetUpgradeValue(1);
				player->m_unk0x334[3] = sub->GetUpgradeValue(2);
			}
			else if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeTimeAttack) {
				player->m_unk0x334[1] = 0.4f;
				player->m_unk0x334[2] = 0.0f;
				player->m_unk0x334[3] = 0.4f;
			}
			else {
				player->m_unk0x334[1] = 0.0f;
				player->m_unk0x334[2] = 0.0f;
				player->m_unk0x334[3] = 0.0f;
			}

			if (m_pCheatDetector->m_active & 0x2000) {
				player->m_unk0x334[3] = 1.0f;
				player->m_unk0x334[1] = 1.0f;
			}
		}
		else {
			switch (player->m_unk0x08) {
			case 5:
				player->m_unk0x334[1] = 1.0f;
				player->m_unk0x334[2] = 0.0f;
				player->m_unk0x334[3] = 0.1f;
				break;
			case 6:
				player->m_unk0x334[1] = 1.0f;
				player->m_unk0x334[2] = 0.5f;
				player->m_unk0x334[3] = 0.6f;
				break;
			default:
				player->m_unk0x334[1] = 0.0f;
				player->m_unk0x334[2] = 0.0f;
				player->m_unk0x334[3] = 0.0f;
			}
		}
	}

	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		if (GfPlayer(i)->m_unk0x08 == 2 && GfPlayer(i)->m_type != 1) {
			GfPlayer(i)->m_unk0x14 = 6;
		}
		else {
			GfPlayer(i)->m_unk0x14 = i + 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x428bf0
int cSecondaryManager::FUN_00428bf0()
{
	int result = 8;
	if (((sGfSettings*) gpGameData)->m_unk0x20c <= 2) {
		result = 4;
	}
	else if (((sGfSettings*) gpGameData)->m_unk0x20c <= 4) {
		result = 6;
	}

	if (FUN_004b4a60("/cars")) {
		int count = FUN_004b4b30("/cars");
		if (count == 4 || count == 6 || count == 8) {
			return count;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x428c50
void cSecondaryManager::ChooseCars()
{
	sCharacterInfo colors[8];
	int models[8];
	int i;
	for (i = 0; i < 8; i++) {
		sCharacterInfo* info = &colors[i];
		info->m_headID = 0;
		info->m_faceID = 0;
		info->m_torsoID = 0;
		info->m_legsID = 0;
	}

	int forced = ChooseAIPlayers(colors, models);
	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		sGfPlayer* player = GfPlayer(i);
		int type = player->m_type;
		if (type == 1) {
			if (forced) {
				player->m_car = *m_pCarCreationData[models[i]];
				player->m_color = colors[i];
			}
			else {
				if (((sGfRace*) gpRaceData)->m_adventureMode) {
					cStoryManager* save = gTheGameManager.m_pStoryManager;
					player->m_color = *(sCharacterInfo*) save->GetCharacter(i != 0, *((int*) player->m_unk0x334));
					if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeBonusGame && ((sGfRace*) gpRaceData)->m_worldID == 0) {
						player->m_car = *m_pCarCreationData[0x2d];
					}
					else {
						player->m_car = *(sBrickCreationWrapper*) gTheGameManager.m_pStoryManager->GetCarCreationData(i != 0, ((sGfRace*) gpRaceData)->m_worldID);
					}
				}
			}
		}
		else if (type == 2) {
			player->m_car = *m_pCarCreationData[models[i]];
			player->m_color = colors[i];
		}
		else if (type == 4) {
			int src = player->m_unk0x18 & 3;
			player->m_car = GfPlayer(src)->m_car;
			player->m_color = GfPlayer(src)->m_color;
		}
	}
}

// FUNCTION: LEGORACERS2 0x428e40
int cSecondaryManager::ChooseAIPlayers(sCharacterInfo* p_characters, int* p_models)
{
	// 0x53eed4 (PS2 GenericRacerNPCs$, Secondaries.cpp); paired by tools/staticpairs.py
	static int GenericRacerNPCs[8] = { 0, 5, 2, 1, 3, 7, 6, 4 };
	// 0x53eef4 (PS2 XalaxRacerNPCs$)
	static int XalaxRacerNPCs[8] = { 53, 54, 55, 56, 57, 58, 59, 60 };

	cGfG554494* characters = (cGfG554494*) gTheGameManager.m_pBodypartManager;
	int base = FirstCarsPerWorld[((sGfRace*) gpRaceData)->m_worldID];
	int count = NumCarsPerWorld[((sGfRace*) gpRaceData)->m_worldID];
	int i;
	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		if (GfPlayer(i)->m_type == 2) {
			sCharacterInfo* pc = &p_characters[i];
			int* pm = &p_models[i];
			int index;
			switch (((sGfRace*) gpRaceData)->m_worldID) {
			case 2:
				if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeAdventureRace && ((sGfRace*) gpRaceData)->m_trackID == 5) {
					index = 0x1f;
				}
				else {
					index = GenericRacerNPCs[i];
				}
				break;
			case 4:
				if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeAdventureRace && ((sGfRace*) gpRaceData)->m_trackID == 5) {
					index = 0x35;
				}
				else {
					index = XalaxRacerNPCs[i];
				}
				break;
			default:
				if (((sGfRace*) gpRaceData)->m_raceType == tRaceTypeAdventureRace) {
					switch (((sGfRace*) gpRaceData)->m_trackID) {
					default:
						index = 8;
						break;
					case 4:
						index = 0xb;
						break;
					case 3:
						index = 10;
						break;
					case 2:
						index = 9;
						break;
					}
				}
				else {
					index = GenericRacerNPCs[i];
				}
				break;
			case 1:
			case 3:
				index = GenericRacerNPCs[i];
				break;
			}

			characters->GetCharacterInfo(g_unk0x543734[index].m_name, *pc);
			int model = g_unk0x543734[index].m_model;
			*pm = model;
			if (model == -2) {
				*pm = i % count + base;
			}
		}
	}

	if (((sGfRace*) gpRaceData)->m_worldID != 3 || !(m_pCheatDetector->m_active & 0x200)) {
		return 0;
	}

	sCharacterInfo color;
	color.m_headID = 0;
	color.m_faceID = 0;
	color.m_legsID = color.m_torsoID = 0;
	characters->GetCharacterInfo(g_unk0x543734[5].m_name, color);
	for (i = 0; i < ((sGfRace*) gpRaceData)->m_unk0x18; i++) {
		if (GfPlayer(i)->m_type == 1) {
			p_characters[i] = color;
			p_models[i] = 0x1a;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x429060
int cSecondaryManager::GetButtonPressed(int p_mask)
{
	m_pControls->ReadSecondaryControllerData(-1);
	for (int i = 0; i <= 2; i++) {
		if (m_pControls->IsControllerActive(i)) {
			if (m_pControls->GetEdgeControlData(i)->m_pressed & p_mask) {
				return 1;
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4290b0
int cSecondaryManager::GetCamera3D(cObject*& p_out)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_camera3DKey[i] == -1) {
			break;
		}
	}

	if (i >= 3) {
		return -1;
	}

	int value = FUN_inline_NextRandom();
	m_camera3DKey[i] = value;
	if (value == -1) {
		m_camera3DKey[i] = 0;
	}

	p_out = m_pCamera3D[i];
	return m_camera3DKey[i];
}

// FUNCTION: LEGORACERS2 0x429130
void cSecondaryManager::ReturnCamera3D(cObject*& p_out, int p_id)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_camera3DKey[i] == p_id) {
			break;
		}
	}

	if (i < 3) {
		m_camera3DKey[i] = -1;
		p_out = 0;
		m_pCamera3D[i]->m_cameraIsActive = 0;
	}
}

// FUNCTION: LEGORACERS2 0x429180
int cSecondaryManager::GetMiniFig(cLegoMiniFig*& p_out)
{
	if (m_miniFigKey != -1) {
		return -1;
	}

	m_miniFigKey = FUN_inline_NextRandom();
	if (m_miniFigKey == -1) {
		m_miniFigKey = 0;
	}

	p_out = m_pMiniFig;
	return m_miniFigKey;
}

// FUNCTION: LEGORACERS2 0x4291e0
void cSecondaryManager::ReturnMiniFig(cLegoMiniFig*& p_out, int p_unused)
{
	m_miniFigKey = -1;
	p_out = 0;
	m_pMiniFig->ChangeMiniFigMode(5);
	m_pMiniFig->m_unk0x64->HeadOverride(0);
}

// FUNCTION: LEGORACERS2 0x429220
int cSecondaryManager::GetAmbientLight(cAmbientLight*& p_out)
{
	if (m_ambLightKey != -1) {
		return -1;
	}

	m_ambLightKey = FUN_inline_NextRandom();
	if (m_ambLightKey == -1) {
		m_ambLightKey = 0;
	}

	p_out = m_pAmbLight;
	return m_ambLightKey;
}

// FUNCTION: LEGORACERS2 0x429280
void cSecondaryManager::ReturnAmbientLight(cAmbientLight*& p_out, int p_unused)
{
	m_ambLightKey = -1;
	p_out = 0;
}

// FUNCTION: LEGORACERS2 0x4292a0
int cSecondaryManager::GetDirectionalLight(cDirectionalLight*& p_out)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_dirLightKey[i] == -1) {
			break;
		}
	}

	if (i >= 3) {
		return -1;
	}

	int value = FUN_inline_NextRandom();
	m_dirLightKey[i] = value;
	if (value == -1) {
		m_dirLightKey[i] = 0;
	}

	p_out = m_pDirLight[i];
	return m_dirLightKey[i];
}

// FUNCTION: LEGORACERS2 0x429320
void cSecondaryManager::ReturnDirectionalLight(cDirectionalLight*& p_out, int p_id)
{
	int i;
	for (i = 0; i < 3; i++) {
		if (m_dirLightKey[i] == p_id) {
			break;
		}
	}

	if (i < 3) {
		m_dirLightKey[i] = -1;
		p_out = 0;
		m_pDirLight[i]->SwitchLight(0);
	}
}

// FUNCTION: LEGORACERS2 0x429370
void cSecondaryManager::LoadGame()
{
	m_secState = tSSSave;
	m_loadSaveState = tSecLSBegin;
	if (((sGfRace*) gpRaceData)->m_adventureMode) {
		gTheGameManager.m_pStoryManager->FUN_00411740();
	}

	for (int i = 0; i < 0x277c; i++) {
		LoadSaveDataBuffer.m_d[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4293b0
void cSecondaryManager::FUN_004293b0()
{
	m_secState = tSSLoad;
	m_loadSaveState = tSecLSBegin;
	for (int i = 0; i < 0x277c; i++) {
		LoadSaveDataBuffer.m_d[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4293d0
void cSecondaryManager::CheckMemCardSpace()
{
	m_secState = tSSCheckSpace;
	m_loadSaveState = tSecLSBegin;
	m_memCard1NotPresent = 0;
}

// FUNCTION: LEGORACERS2 0x4293f0
void cSecondaryManager::SetScreenResolution(int p_value)
{
	m_memoryCardSlot = p_value;
}

// FUNCTION: LEGORACERS2 0x429400
int cSecondaryManager::FUN_00429400()
{
	int result = 0;
	cFileCat::GetFileCat()->FUN_004a2d80(1, 1);

	sFileName path;
	GfSave()->FUN_0040a7d0(path.m_name, 0);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x53eecc);
	strcat(path.m_name, "\\");
	strcat(path.m_name, g_unk0x53eed0);
	if (cFile::FileExists(path.m_name)) {
		cFile file(path.m_name, tFileRead, 0);
		int size = file.Size();
		if (size == 0x9df0) {
			result = file.Read(&LoadSaveDataBuffer, size, 1);
			file.CloseFile();
			if (result) {
				result = FUN_004285a0();
			}
		}
	}

	cFileCat::GetFileCat()->FUN_004a2d80(1, 0);
	if (result) {
		SetUpStuffAfterLoadingGameData();
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x429580
void cSecondaryManager::SetUpStuffAfterLoadingGameData()
{
	for (int i = 0; i < 2; i++) {
		((sControlSetup*) gpGameData)->SetPlayerName(*((const sPlayerName*) (((sGfSettings*) gpGameData)->m_unk0x04 + i * 0x14)), i);
	}

	SetSoundSettings();
	SetSoundQuality();
	gpRenderer->SetOptions(((sGfSettings*) gpGameData)->m_unk0x20c, ((sGfSettings*) gpGameData)->m_unk0x210, ((sGfSettings*) gpGameData)->m_unk0x214);

	int value;
	if (GfSave()->FUN_0040a540(0, &value)) {
		((sGfSettings*) gpGameData)->m_language = (eLanguageType) value;
	}

	SetNewLanguage(((sGfSettings*) gpGameData)->m_language);
}

// FUNCTION: LEGORACERS2 0x429620
int cSecondaryManager::FUN_00429620(const sDisplayMode* p_mode)
{
	if (gpDisplayChars->m_fullscreen == 0) {
		return 0;
	}

	int unit = -1;
	if (m_frontEndStarted) {
		unit = gTheGameManager.m_pOverlayTextureManager->FUN_inline_Entry(0xb2)->m_page;
	}

	cRenderer* display = gpRenderer;
	display->SetLoadingTexture(unit);

	// One mode variable: the current mode, later the new one handed to the app (the original keeps
	// it in memory from the start, address taken below); `old` is the copy the retry uses, copied
	// member by member from `mode` (a struct copy `old = mode` re-reads the GetDisplayMode result).
	sDisplayMode mode = *cApplication::GetApp()->GetDisplayMode();
	sDisplayMode old;
	old.m_width = mode.m_width;
	old.m_height = mode.m_height;
	old.m_bpp = mode.m_bpp;
	display = gpRenderer;
	int ok = display->SetScreenResolution(p_mode->m_width, p_mode->m_height, p_mode->m_bpp, 0);
	// The exit path shares the final `return ok` (L15 tail duplication copies it back): an early `return`
	// there lets c2 fold ok to 0 (`xor eax,eax`) and merge it with the first exit, which kills the late pushes.
	if (ok == 0 && gpRenderer->SetScreenResolution(old.m_width, old.m_height, old.m_bpp, 0) == 0) {
		cSecondaryManager::RequestExitGame();
	} else {
		ResetCameraViewport();
		if (ok) {
			mode = *p_mode;
			cApplication::GetApp()->SetDisplayMode(&mode, 0);
		}
	}

	return ok;
}

// FUNCTION: LEGORACERS2 0x429730
void cSecondaryManager::StartCharacterBuilder(int p_player)
{
	m_pCharacterBuilder->Begin(p_player);
	m_secState = tSSCharacterBuilder;
}

// FUNCTION: LEGORACERS2 0x429750
void cSecondaryManager::StartCarBuilder(int p_player, int p_b)
{
	int flag = 1;
	if (((sGfRace*) gpRaceData)->m_adventureMode && p_b) {
		flag = 0;
	}

	m_pCarBuilder->Begin(p_player, p_b, flag);
	m_secState = tSSCarBuilder;
}

// FUNCTION: LEGORACERS2 0x429790
void cSecondaryManager::SetVideoToPlay(const char* p_name)
{
	char* base = g_unk0x553888;
	GfSave()->GetLR2DirectoryPath(&base, 0);
	sprintf(m_videoName.m_name, "%s%s", base, p_name);
}

// File-local helpers for StartFrontEnd (the original builds every description in place on the stack).

// Four floats set in the body of an inline constructor (the original's temporaries: one stack slot
// per argument, like sQuatC / Vector).

// The directional lights' description: the header (the original copies g_unk0x67a418 into a
// header local first and that into the description) and what cLightData and
// cDirectionalLight read at 0x34 / 0x64 (sLightDesc layout; 0x70 bytes on the stack).
struct sGfLightDesc {
	sGfLightDesc(const sInitCObject& p_head, const sVec4& p_ambient, const sVec4& p_diffuse, const sVec4& p_specular,
		const Vector& p_direction)
		: m_head(p_head), m_ambient(p_ambient), m_diffuse(p_diffuse), m_specular(p_specular), m_direction(p_direction)
	{
	}

	sInitCObject m_head; // 0x00
	sVec4 m_ambient;          // 0x34
	sVec4 m_diffuse;          // 0x44
	sVec4 m_specular;         // 0x54
	Vector m_direction;        // 0x64
};

// The ambient light's description (sAmbientLightDesc layout), flags from an cObjectControl temporary
// and a 4-byte colour built byte by byte.
struct sGfAmbientLightDesc : public sInitCObject {
	sGfAmbientLightDesc(cRGBA p_colour)
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)),
		  m_colour(p_colour)
	{
	}

	cRGBA m_colour; // 0x34
};

// FUNCTION: LEGORACERS2 0x4297d0
void cSecondaryManager::StartFrontEnd(int p_world)
{
	int i;

	m_frontEndStarted = 1;
	m_minimalFrontEndWorldID = p_world;
	gpRenderer->SetVideoRAMScheme(((sGfSettings*) gpGameData)->m_vRAMSchemeSecondaries);
	gpRenderer->SetLoadingState(0);
	g_overlayManager.SetNumLayersOnTop(2);
	cLoadingScreensManager* progress = gTheGameManager.m_pLoadingScreensManager;
	progress->Begin(1);
	if (gpRenderer->SetLoadingState(2) == 0) {
		cSecondaryManager::RequestExitGame();
	}

	progress->Update(1);
	gpRenderer->SetLoadingState(1);
	m_pCamera->SetCameraActive();
	cSoundInterface::GetSoundSystem(1)->ListenerAdd((String24*) ((char*) m_pCamera + 0x10), m_pCamera);
	cSoundInterface::GetSoundSystem(1)->MasterSetReverb(0.0f, 0.0f);
	if (gTheGameManager.m_pReverbAreaManager) {
		gTheGameManager.m_pReverbAreaManager->Reset();
	}

	cMobilePhysics::ChangeGravity(0.0f);
	GfSave()->LoadEverPresentThings(1);
	progress->FUN_00502a10(0.05f);
	progress->Update(0);
	gTheGameManager.m_pOverlayTextureManager->LoadMouseCursorTextures();
	progress->FUN_00502a10(0.1f);
	progress->Update(0);
	((cGfG554494*) gTheGameManager.m_pBodypartManager)->CacheAllTheThingsThatNeedCaching();
	progress->FUN_00502a10(0.2f);
	progress->Update(0);
	gTheGameManager.m_pNPCTextManager->LoadNPCs(-1);
	progress->FUN_00502a10(0.3f);
	progress->Update(0);

	// The three cameras.
	sInitCObject camHead(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888));
	sGmCameraDesc desc(camHead, sViewport(0, 0, 0, 0), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), Vector(0.0f, 0.0f, 0.0f), 0, 0, 0, 0, 1, 0.01f);
	for (i = 0; i < 3; i++) {
		m_pCamera3D[i] = new cCamera((sCameraDesc*) &desc);
		m_pCamera3D[i]->InitialiseObject();
		cObjectControl& flags = m_pCamera3D[i]->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		flags.NoAutoDelete = 1;
		m_pCamera3D[i]->m_viewOverlaysType = -1;
		m_pCamera3D[i]->m_cameraIsActive = 0;
		m_pCamera3D[i]->m_variableAspect = 0;
		m_pCamera3D[i]->m_far = 128.0f;
	}

	progress->FUN_00502a10(0.32f);
	progress->Update(0);

	// The character.
	sMiniFigDesc figure(0, 5, 0, 0, 0, NoName);
	m_pMiniFig = new cLegoMiniFig(figure);
	m_pMiniFig->InitialiseObject();
	progress->FUN_00502a10(0.33f);
	progress->Update(0);

	// The ambient light.
	sGfAmbientLightDesc ambient(cRGBA(0x96, 0x96, 0x96, 0xff));
	m_pAmbLight = new cAmbientLight((sObjectDesc*) &ambient);
	m_pAmbLight->InitialiseObject();

	// The three directional lights. REAL BUG fixed (L1b): the colours were given in the order of the
	// two-argument constructor (sLightInit), which swapped cLightData's 0x10 and 0x20 colours against the
	// original; the original builds an sLightDesc-shaped block and uses the one-argument constructor.
	sInitCObject head = g_unk0x67a418;
	sGfLightDesc lightDesc(head, sVec4(0.5f, 0.5f, 0.5f, 1.0f), sVec4(1.0f, 1.0f, 1.0f, 1.0f),
		sVec4(0.5f, 0.5f, 0.5f, 1.0f), Vector(0.0f, -1.0f, 0.0f));
	for (i = 0; i < 3; i++) {
		m_pDirLight[i] = new cDirectionalLight((sObjectDesc*) &lightDesc);
		m_pDirLight[i]->InitialiseObject();
		m_pDirLight[i]->SwitchLight(0);
	}

	progress->FUN_00502a10(0.34f);
	progress->Update(0);

	// The car builder's brick list.
	sFileName empty(g_unk0x553888);
	sFileName* nameD = &empty;
	sFileName* nameC;
	if (p_world < 0) {
		nameC = &UniqueBrickNamesFile;
	}
	else {
		nameC = &g_uniqueBricksGeneric;
		nameD = &((sFileName*) &UniqueBrickNamesWorldSpecific)[p_world];
	}

	sBrickCreationWrapper* list[40];
	int total = 0;
	for (i = 0; i < 5; i++) {
		if (i == p_world || p_world == -1) {
			for (int slot = 0; slot < 8; slot++) {
				list[total++] = (sBrickCreationWrapper*) ((char*) gpGameData + 0x94c + i * 0x17a0 + slot * 0x2f4);
			}
		}
	}

	sInitLegoUniqueBlocks bricks(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888)));
	*(sFileName*) bricks.m_name0x60 = UniqueBrickNamesFile;
	*(sFileName*) bricks.m_name0xe0 = *nameC;
	*(sFileName*) bricks.m_name0x160 = *nameD;
	bricks.m_unk0x1e0 = m_pCarCreationData;
	bricks.m_unk0x1e4 = 0x2e;
	bricks.m_unk0x1e8 = list;
	bricks.m_unk0x1ec = total;
	bricks.m_unk0x1f0 = 1;
	bricks.m_useCollision = 1;
	bricks.m_unk0x279fc = 0.34f;
	bricks.m_unk0x27a00 = 0.7f;
	m_pUniqueBlocksManager = new cLegoUniqueBlocks((sObjectDesc*) &bricks, (sUniqueBricksInit*) bricks.m_name0x60);
	m_pUniqueBlocksManager->InitialiseObject();

	m_pCarBuilder->Initialise(gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle], p_world);
	progress->FUN_00502a10(0.8f);
	progress->Update(0);
	if (p_world == -1) {
		m_pCharacterBuilder->Initialise(gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle]);
		progress->FUN_00502a10(0.9f);
		progress->Update(0);
		gTheGameManager.m_pOverlayTextureManager->FUN_00435b40(0);
		progress->FUN_00502a10(0.95f);
		progress->Update(0);
		m_pBackGroundManager->Begin();
		m_pCircularThing->Begin();
		LoadLanguageStrings();
	}

	cSoundInterface::GetSoundSystem(1)->UpLoadAllSounds();
	progress->FUN_00502a10(1.0f);
	progress->Update(0);
	gTheGameManager.m_pLoadingScreensManager->End();
	if (gpRenderer->SetLoadingState(2) == 0) {
		cSecondaryManager::RequestExitGame();
	}

	ResetCameraViewport();
	((sGfSettings*) gpGameData)->m_vRAMSchemeSecondaries = gpRenderer->GetVideoRAMScheme();
	m_pMouseControl->Begin();
	cSoundInterface::GetSoundSystem(1)->MasterPauseSounds(0);
	GfSave()->PlayMusic(0, 1);
	FUN_inline_GetFrameTimer()->ResetTimer(0);
}

// FUNCTION: LEGORACERS2 0x42a2e0
void cDirectionalLight::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		CreateLight();
	}

	cObject::InitialiseObject();
	SetLightInfo();
	SwitchLight(!((m_flags.FUN_inline_Bits() >> 1 & 8) | (m_flags.FUN_inline_Bits() & 8)));
}

// 0x42a330 is cDirectionalLight's scalar deleting destructor (compiler-generated).

// FUNCTION: LEGORACERS2 0x42a360
void cAmbientLight::InitialiseObject()
{
	cObject::InitialiseObject();
	if (((sObjectDesc*) &m_flags)->GetEditorSleepAll() == 0) {
		SetLightInfo();
	}
}

// FUNCTION: LEGORACERS2 0x42a380
void cSecondaryManager::FinishFrontEnd(int p_a)
{
	if (DoCDCheck(1)) {
		int i;

		m_frontEndStarted = 0;
		if (p_a) {
			SetRaceData();
		}

		g_overlayManager.SetNumLayersOnTop(0);
		GfSave()->StopMusic();
		m_pMouseControl->End();
		if (m_minimalFrontEndWorldID == -1) {
			DestroyLanguageStrings();
			m_pCircularThing->End();
			m_pBackGroundManager->End();
			gTheGameManager.m_pOverlayTextureManager->RemovePlayerFaceTextures(0);
			m_pCharacterBuilder->Destroy();
		}

		m_pCarBuilder->Destroy();

		if (m_pUniqueBlocksManager) {
			m_pUniqueBlocksManager->ShutDownObject();
			delete m_pUniqueBlocksManager;
			m_pUniqueBlocksManager = 0;
		}

		for (i = 2; i >= 0; i--) {
			if (m_pDirLight[i]) {
				m_pDirLight[i]->ShutDownObject();
				delete m_pDirLight[i];
				m_pDirLight[i] = 0;
			}
		}

		if (m_pAmbLight) {
			m_pAmbLight->ShutDownObject();
			delete m_pAmbLight;
			m_pAmbLight = 0;
		}

		if (m_pMiniFig) {
			m_pMiniFig->ShutDownObject();
			delete m_pMiniFig;
			m_pMiniFig = 0;
		}

		for (i = 2; i >= 0; i--) {
			if (m_pCamera3D[i]) {
				m_pCamera3D[i]->ShutDownObject();
				delete m_pCamera3D[i];
				m_pCamera3D[i] = 0;
			}
		}

		gTheGameManager.m_pNPCTextManager->DestroyNPCs(-1);
		((cGfG554494*) gTheGameManager.m_pBodypartManager)->TrashAllTheThingsThatNeedTrashing();
		gTheGameManager.m_pOverlayTextureManager->RemoveMouseCursorTextures();
		GfSave()->DestroyEverPresentThings(1);
		cSoundInterface::GetSoundSystem(1)->ListenerRemove(m_pCamera);
		m_pCamera->m_cameraIsActive = 0;
		gTheGameManager.m_pDemoManager->Sleep();
		cSoundInterface::GetSoundSystem(1)->UpdateSoundSystem(-1);
		cSoundInterface::GetSoundSystem(1)->FlushCache(0);
	}
}

// FUNCTION: LEGORACERS2 0x42a550
void cSecondaryManager::LoadLanguageStrings()
{
	if (m_pLanguageStringsBuffer == 0) {
		sFileName path;
		m_pLanguageStringsBuffer = cMemorySystem::GetMemorySys()->GetMemory(960000, "Language strings store");
		unsigned int mask = 8;
		if (cApplication::GetApp()->IsNTSCBuild() == 0) {
			mask = 0xfffffff7;
		}

		char* data = (char*) m_pLanguageStringsBuffer;
		for (int i = 0; i < 9; i++) {
			if (!(mask & (1 << i))) {
				m_pLanguageStrings[i] = 0;
			}
			else {
				sprintf(path.m_name, "%s.%s", (const char*) &LocalisationFileRootName, LocalisationFileExtensions[i]);
				cFile file(path.m_name, tFileRead, 0);
				int size = file.Size();
				file.Read(data, size, 1);
				file.CloseFile();
				m_pLanguageStrings[i] = data;
				data += 120000;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x42a660
void cSecondaryManager::DestroyLanguageStrings()
{
	if (m_pLanguageStringsBuffer) {
		for (int i = 8; i >= 0; i--) {
			m_pLanguageStrings[i] = 0;
		}

		if (m_pLanguageStringsBuffer) {
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_pLanguageStringsBuffer);
			m_pLanguageStringsBuffer = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42a6b0
void cSecondaryManager::SetNewLanguage(int p_index)
{
	void* data = 0;
	if (m_frontEndStarted == 0 || (data = m_pLanguageStrings[p_index]) != 0) {
		g_unk0x679b70->LoadLocalisationFile(p_index, data, 0x10);
		GfSave()->SetDefaultPlayerNames();
	}
}

// FUNCTION: LEGORACERS2 0x42a6f0
void cSecondaryManager::LoadStuffNeededForCDCheck()
{
	cRenderer* display = gpRenderer;
	display->SetLoadingState(0);
	gTheGameManager.m_pFontManager->LoadFonts(tLegoFontModeBootCDCheck);
	gTheGameManager.m_pSpecialCharManager->LoadTextures();
	m_pCamera->SetCameraActive();
	display = gpRenderer;
	if (display->SetLoadingState(2) == 0) {
		cSecondaryManager::RequestExitGame();
	}
}

// FUNCTION: LEGORACERS2 0x42a740
void cSecondaryManager::DestroyStuffNeededForCDCheck()
{
	m_pCamera->m_cameraIsActive = 0;
	gTheGameManager.m_pSpecialCharManager->UnloadTextures();
	gTheGameManager.m_pFontManager->DestroyFonts(tLegoFontModeBootCDCheck);
}

// FUNCTION: LEGORACERS2 0x42a770
void cSecondaryManager::StartTheRace(int p_a)
{
	if (m_frontEndStarted) {
		FinishFrontEnd(1);
	}
	else {
		SetRaceData();
	}

	gTheGameManager.m_gameState = tGSLoadWorld;
	gTheGameManager.m_waiting = 0;
	m_secState = tSSSleep;
	if (p_a) {
		m_pBackGroundManager->SetMode(0);
		m_pMenuBoxManager->SwitchOnOff(0);
		m_pCircularThing->SwitchOnOff(0);
	}
}

// FUNCTION: LEGORACERS2 0x42a7e0
sGfRaceCar* cSecondaryManager::InformRaceHasFinished()
{
	sGfRace* race = ((sGfRace*) gpRaceData);
	sGfRaceCar* result = 0;
	int i;
	for (i = 0; i < race->m_unk0x18; i++) {
		sGfRaceCar* car = race->m_unk0x28[i];
		if (car->m_unk0x120->m_unk0x3c == 1) {
			result = car;
			break;
		}
	}

	switch (race->m_raceType) {
	case tRaceTypeLeague:
		if (race->m_gameType != tGameTypeNetwork && result == race->m_unk0x28[0]) {
			race->m_unk0x1a74 = race->m_unk0x1a74 + 1;
		}

		((sGfRace*) gpRaceData)->m_unk0x1a70++;
		break;
	case tRaceTypeAdventureRace:
		gTheGameManager.m_pStoryManager->InformRaceResult((sUnk0x554474Sub0x70*) result);
		return result;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x42a860
void cSecondaryManager::RequestExitGame()
{
	g_unk0x67a4a0.m_destroyRequested = 1;
}

// FUNCTION: LEGORACERS2 0x42a870
void cSecondaryManager::FindAndStoreAvailableScreenReses()
{
	m_numAvailableScreenReses = 0;
	int count = gpRenderer->GetNumScreenResolutions();
	for (int index = 0; index < count; index++) {
		sDisplayMode mode;
		int refresh;

		gpRenderer->GetScreenResolution(index, &mode.m_width, &mode.m_height, &mode.m_bpp, &refresh);
		if (mode.m_bpp != 0x10 && mode.m_bpp != 0x20) {
			continue;
		}

		int slow = 0;
		int level = gpRenderer->GetTextureMemory();
		if (level != 0 && level <= 0x18) {
			slow = 1;
		}

		if ((mode.m_width <= 0x280 && mode.m_height <= 0x1e0) || (mode.m_width == 800 && mode.m_height == 600) ||
			(mode.m_width == 0x400 && mode.m_height == 0x300) ||
			(!slow && ((mode.m_width == 0x500 && mode.m_height == 0x400) || (mode.m_width == 0x640 && mode.m_height == 0x4b0)))) {
			int after = 1;
			if (m_numAvailableScreenReses >= 0x32 && m_unk0x264[0].m_width < 0x280) {
				after = 0;
			}

			int found = 0;
			int j;
			for (j = 0; j < m_numAvailableScreenReses; j++) {
				sDisplayMode* entry = &m_unk0x264[j];
				if (mode.m_width == entry->m_width && mode.m_height == entry->m_height && mode.m_bpp == entry->m_bpp) {
					found = 1;
					break;
				}

				if (mode.m_width < entry->m_width ||
					(mode.m_width == entry->m_width &&
					 (mode.m_height < entry->m_height || (mode.m_height == entry->m_height && mode.m_bpp < entry->m_bpp)))) {
					break;
				}
			}

			if (found) {
				continue;
			}

			if (!after) {
				j--;
			}

			if (j >= 0 && j < 0x32) {
				sDisplayMode* dst;
				sDisplayMode* src;
				int step;
				int moves;
				if (after) {
					int n = m_numAvailableScreenReses;
					if (n >= 0x32) {
						n = 0x31;
					}

					moves = n - j;
					dst = &m_unk0x264[n];
					src = dst - 1;
					step = -1;
				}
				else {
					dst = &m_unk0x264[0];
					src = dst + 1;
					moves = j;
					step = 1;
				}

				for (; moves > 0; moves--) {
					*dst = *src;
					dst += step;
					src += step;
				}

				m_unk0x264[j] = mode;
				if (++m_numAvailableScreenReses > 0x32) {
					m_numAvailableScreenReses = 0x32;
				}
			}
		}

	}
}

// FUNCTION: LEGORACERS2 0x42aac0
void cSecondaryManager::ResetCameraViewport()
{
	m_pCamera->SetDimensions(sViewport(0, 0, gpDisplayChars->m_width, gpDisplayChars->m_height));
}

// FUNCTION: LEGORACERS2 0x42ab00
void cSecondaryManager::FindKeyboardLayoutType()
{
	CHAR name[12];

	m_keyboardLayoutLanguage = tLanguageEnglish;
	if (GetKeyboardLayoutNameA(name)) {
		unsigned int value = 0;
		char* cursor = name;
		int i = 0;
		do {
			char ch = *cursor;
			int digit;
			if (ch >= '0' && ch <= '9') {
				digit = ch - '0';
			}
			else if (ch >= 'a' && ch <= 'f') {
				digit = ch - 'a' + 10;
			}
			else if (ch >= 'A' && ch <= 'F') {
				digit = ch - 'A' + 10;
			}
			else {
				return;
			}

			value = value * 16 + digit;
			i++;
			cursor++;
		} while (i < 8);

		switch (value & 0x3ff) {
		case 9:
			m_keyboardLayoutLanguage = ((value & 0xfc00) != 0x400) ? tLanguageEnglish : tLanguageAmerican;
			return;
		case 6:
			m_keyboardLayoutLanguage = tLanguageDanish;
			return;
		case 0x13:
			m_keyboardLayoutLanguage = tLanguageDutch;
			return;
		case 0xc:
			m_keyboardLayoutLanguage = tLanguageFrench;
			return;
		case 7:
		case 8:
			m_keyboardLayoutLanguage = tLanguageGerman;
			return;
		case 0x10:
			m_keyboardLayoutLanguage = tLanguageItalian;
			return;
		case 3:
		case 10:
		case 0x2d:
			m_keyboardLayoutLanguage = tLanguageSpanish;
			return;
		case 0x1d:
			m_keyboardLayoutLanguage = tLanguageSwedish;
			return;
		default:
			m_keyboardLayoutLanguage = tLanguageEnglish;
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42ac90
int cSecondaryManager::DoCDCheck(int p_a)
{
	if (cFile::UserFunc_GetFileSysMode() != 3) {
		return 1;
	}

	if (m_cdCheckActive != 0) {
		if (m_secState == tSSSleep) {
			m_pControls->ReadSecondaryControllerData(-1);
		}

		if (m_pControls->AnyControllerActivity() == 0) {
			return 0;
		}
	}

	int result = gTheGameManager.FUN_0040a6d0();
	if (p_a) {
		if (result) {
			cTextString** texts = (cTextString**) m_pCDCheckStrings;
			for (int i = 0; i < 2; i++) {
				if (texts[i]) {
					texts[i]->Free();
					texts[i] = 0;
				}
			}

			m_cdCheckActive = 0;
		}
		else {
			if (m_pCDCheckStrings[0] == 0) {
				sTextStringProps desc;
				desc.m_font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle];
				desc.m_layer = 0xf;
				m_pCDCheckStrings[0] = (int) g_overlayManager.GetTextString(desc, -1);
				m_pCDCheckStrings[1] = (int) g_overlayManager.GetTextString(desc, -1);

				float scale = 0.5f;
				((cTextString*) m_pCDCheckStrings[0])->SetScale(scale);
				((cTextString*) m_pCDCheckStrings[0])->SetText(0x39f, 9, 0);
				float width0 = ((cTextString*) m_pCDCheckStrings[0])->m_width;
				if (width0 > 0.8f) {
					scale = (0.8f / width0) * 0.5f;
				}

				((cTextString*) m_pCDCheckStrings[0])->SetScale(scale);
				((cTextString*) m_pCDCheckStrings[0])->SetPosition(sVec2(0.5f, 0.45f), -1);
				((cTextString*) m_pCDCheckStrings[0])->SetText(0x39f, 9, 0);

				scale = 0.5f;
				((cTextString*) m_pCDCheckStrings[1])->SetScale(scale);
				((cTextString*) m_pCDCheckStrings[1])->SetText(0x2b, 9, 0);
				float width1 = ((cTextString*) m_pCDCheckStrings[1])->m_width;
				if (width1 > 0.8f) {
					scale = (0.8f / width1) * 0.5f;
				}

				((cTextString*) m_pCDCheckStrings[1])->SetScale(scale);
				((cTextString*) m_pCDCheckStrings[1])->SetPosition(sVec2(0.5f, 0.52f), -1);
				((cTextString*) m_pCDCheckStrings[1])->SetText(0x2b, 9, 0);
			}

			m_cdCheckActive = 1;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x42af30
int FUN_0042af30()
{
	if (GetDriveTypeA(0) == DRIVE_CDROM) {
		cSecondaryManager::RequestExitGame();
		return 1;
	}

	return 0;
}
