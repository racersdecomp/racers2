#include "speedconv.h"
#include "descinit.h"
#include "startlights.h"
#include "gamestatics.h"
#include "cheatinput.h"
#include "gamemgr.h"
#include "factoryrefs.h"
#include "hud.h"
#include "frontend.h"

#include "attractmode.h"
#include "cinematicmanager.h"
#include "effectsmanager.h"
#include "firework.h"
#include "rageflame.h"
#include "aisupervisor.h"
#include "bonusgame.h"
#include "pausescreen.h"
#include "reverb.h"
#include "secondaryfxmanager.h"
#include "uniquebricks.h"
#include "vizshapes.h"

#include "display.h"
#include "file.h"
#include "filecat.h"
#include "screenshot.h"
#include "app.h"
#include "memmanager.h"
#include "overlay.h"
#include <stdio.h>
#include <string.h>
#include <new.h>
#include <windows.h>
#include <shfolder.h>

// ci-ui merge: gamemgr.h placeholders forward to the real classes (inline, so calls name the real functions).
#include "gamenet.h"
#include "aitrack.h"
#include "checkpoint.h"
#include "minifig.h"
#include "unk5331f0.h" // (also stubs_g6.h: Instance)
#include "racemanager.h"
#include "localisation.h"
#include "screenprinter.h"
#include "fontset.h"
#include "gameprogress.h"
#include "hudgraphics.h"
#include "battlemanager.h"
#include "impactsounds.h"
#include "specialglyphs.h"
#include "gameflow.h"
#include "unk679e34.h"
#include "window.h"



// Unit 0x406dd0 - 0x40a870. Compiler-generated static initialisers, in order: 0x406dd0/0x406de0
// (maths.h 2 pi, pi at 0x52f510), 0x406e00, 0x406e30, 0x406e60 (NoName), 0x406e80, 0x406eb0,
// 0x406ed0/0x406ee0 (the description of the manager), 0x406f40 (constructs the manager and
// registers its destructor) and 0x406f80/0x406f90.

// Initialised pointers into the manager (+0x130 settings, +0x80ec game state).
// GLOBAL: LEGORACERS2 0x53e3bc
sGameData* gpGameData = &gTheGameManager.m_gameData;

// GLOBAL: LEGORACERS2 0x53e3c0
sRaceData* gpRaceData = &gTheGameManager.m_raceData;

// The unit's initialised data is laid out in declaration order (notes/vc6_data_order.md): the language file
// extensions follow the two pointers, and the registry key / value names follow them as char arrays (two keys
// and "Config" are unreferenced; a pooled literal would sit among the functions' strings and would be shared).
// GLOBAL: LEGORACERS2 0x53e3c4
char LocalisationFileExtensions[9][4] = {"dan", "dut", "bri", "ame", "fre", "ger", "ita", "spa", "swe"};

// GLOBAL: LEGORACERS2 0x53e3e8
static char g_unk0x53e3e8[] = "Software\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e410
static char g_unk0x53e410[] = "Software\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e438
static char g_unk0x53e438[] = "Config";
// GLOBAL: LEGORACERS2 0x53e440
static char g_regKeyUser[] = "Software\\LEGO media\\games\\LEGO Racers 2"; // HKEY_CURRENT_USER key path. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x53e468
static char g_regValueLanguage[] = "Language"; // registry value name. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x53e474
static char g_regKeyMachine[] = "SOFTWARE\\LEGO media\\games\\LEGO Racers 2"; // HKEY_LOCAL_MACHINE key path. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x53e49c
static char g_regValueMoviesPath[] = "moviespath"; // registry value name. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x53e4a8
static char g_regValueCDPath[] = "CDpath"; // registry value name. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x5542c0
sInitGameManager GameManagerInit = sInitGameManager(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Game Manager"), &String24(g_emptyName)));

// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x5542f4
char g_installFolder[0x100];

// GLOBAL: LEGORACERS2 0x5543f8
cGameManager gTheGameManager = cGameManager(&GameManagerInit);

// GLOBAL: LEGORACERS2 0x55dfe0
sFileName LocalisationFileRootName = sFileName("Game Data\\Text\\Lego Strings");

// FUNCTION: LEGORACERS2 0x406fa0
cGameManager::cGameManager(sInitGameManager* p_desc)
	: cObject(tGeneral, p_desc, 0), m_gameState(tGSSecondaries), m_waiting(0), m_nextWorld(-1), m_initialisedOK(0), m_bootVideosPlayed(0), m_pPauseDetector(0),
	  m_pPauseController(0), m_pLocalisationStringsManager(0), m_pSecondaryManager(0), m_pRaceManager(0), m_pBattleManager(0), m_pFoyerManager(0), m_pHUDManager(0),
	  m_pStoryManager(0), m_pOverlayTextureManager(0), m_pTextBoxManager(0), m_pNPCTextManager(0), m_pBodypartManager(0), m_pUniqueBlocksManager(0), m_pEffectsManager(0),
	  m_pWeaponsManager(0), m_pMenuManager(0), m_pSpecialCharManager(0), m_pNetControl(0), m_pBonusGameManager(0), m_pKillSphereSupervisor(0), m_pReverbAreaManager(0),
	  m_pCollSFXManager(0), m_pLoadingScreensManager(0), m_pEndCredits(0), m_pWorld(0), m_loadedWorldID(-1)
{
	for (int i = 0; i < 3; i++) {
		m_pCameras[i] = 0;
	}
}

// 0x4071a0 is sBestTime::sBestTime (inline, gamemanager.h).

// 0x4071d0: scalar deleting destructor (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4071d0
// cGameManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x407240
cGameManager::~cGameManager()
{
}

// File-local helpers for InitialiseObject (0x407250).



// The Bodypart Manager's description: the head and the eight part list file names, copied in from named
// sFileNames (copy construction only: the original calls no sFileName constructor for them).
// UNSURE-NAME: the member names follow cBodypartManager's.
struct sGmBodyDesc {
	sGmBodyDesc(const sInitCObject& p_head, const sFileName& p_0, const sFileName& p_1, const sFileName& p_2,
		const sFileName& p_3, const sFileName& p_4, const sFileName& p_5, const sFileName& p_6, const sFileName& p_7)
		: m_head(p_head), m_headsFile(p_0), m_torsosFile(p_1), m_legsFile(p_2), m_facesFile(p_3), m_alienHeadsFile(p_4),
		  m_alienTorsosFile(p_5), m_ramaHeadsFile(p_6), m_ramaTorsosFile(p_7)
	{
	}

	sInitCObject m_head;  // 0x00
	sFileName m_headsFile; // 0x34
	sFileName m_torsosFile; // 0xb4
	sFileName m_legsFile; // 0x134
	sFileName m_facesFile; // 0x1b4
	sFileName m_alienHeadsFile; // 0x234
	sFileName m_alienTorsosFile; // 0x2b4
	sFileName m_ramaHeadsFile; // 0x334
	sFileName m_ramaTorsosFile; // 0x3b4
};

// FUNCTION: LEGORACERS2 0x407250
void cGameManager::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_initialisedOK = cSecondaryManager::CheckGameIsNotRunningStraightOffCDCosThatWouldBeVeryNaughtyAccordingToLego() == 0;
		if (m_initialisedOK == 0) {
			return;
		}

		SetUpPhotoDirectory();
		InitCollisionSystem();
		for (int i = 0; i < 8; i++) {
			gpControlInterface->AssignControls(this, i, 1, 0);
			m_pControllers[i] = gpControlInterface->GetController(this, i, 0, 1);
		}

		InitialiseGameData();
		InitialiseRaceData();
		InitialiseInitRaceData();
		m_pLocalisationStringsManager = new cLocalisationStringsManager;
		m_pLocalisationStringsManager->Initialise(LocalisationFileRootName, LocalisationFileExtensions[0], 9);
		m_pLocalisationStringsManager->LoadLocalisationFile(gpGameData->m_language, 0, 0x10);
		g_overlayManager.RegisterLocalisationManager(m_pLocalisationStringsManager);
		SetDefaultPlayerNames();
		m_pFontManager = new cLegoFontManager;
		m_pFontManager->Initialise();

		sInitCObject pauseDesc(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Pause Detector"), &String24(g_emptyName));
		m_pPauseDetector = new cPauseDetector(&pauseDesc);
		m_pPauseDetector->GetControl().SetNoAutoDelete(1);
		m_pPauseDetector->InitialiseObject();
		m_pPauseController = new cLegoPauseController;
		m_pPauseController->Initialise();
		cSoundInterface::GetSoundSystem(1)->SetFileRootPath("host0:..\\");

		sFileName heads("game data\\characters\\heads\\heads.txt");
		sFileName torsos("game data\\characters\\bodies\\torsos.txt");
		sFileName legs("game data\\characters\\bodies\\legs.txt");
		sFileName faces("game data\\characters\\heads\\faces.txt");
		sFileName alienHeads("game data\\Aliens\\alien heads\\heads.txt");
		sFileName alienTorsos("game data\\Aliens\\alien bodies\\torsos.txt");
		sFileName ramaHeads("game data\\Ramas\\rama heads\\heads.txt");
		sFileName ramaTorsos("game data\\Ramas\\Rama bodies\\torsos.txt");
		sGmBodyDesc bodyDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Bodypart Manager"), &String24(g_emptyName)), heads, torsos,
			legs, faces, alienHeads, alienTorsos, ramaHeads, ramaTorsos);
		m_pBodypartManager = new cBodypartManager(&bodyDesc.m_head, &bodyDesc.m_headsFile);
		m_pBodypartManager->GetControl().SetNoAutoDelete(1);
		m_pBodypartManager->InitialiseObject();

		m_pOverlayTextureManager = new cOverlayTextureManager;
		m_pStoryManager = new cStoryManager;
		m_pStoryManager->Initialise();

		sInitSecondaryManager secondaryDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Secondary Manager"), &String24(g_emptyName)));
		m_pSecondaryManager = new cSecondaryManager(&secondaryDesc);
		m_pSecondaryManager->GetControl().SetNoAutoDelete(1);
		m_pSecondaryManager->InitialiseObject();

		sInitCObject killDesc(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("KillSphereSupervisor"), &String24(g_emptyName));
		m_pKillSphereSupervisor = new cKillSphereSupervisor(killDesc);
		m_pKillSphereSupervisor->GetControl().SetNoAutoDelete(1);
		m_pKillSphereSupervisor->InitialiseObject();

		sInitCObject reverbDesc(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("ReverbManager"), &String24(g_emptyName));
		m_pReverbAreaManager = new cReverbAreaManager(&reverbDesc);
		m_pReverbAreaManager->GetControl().SetNoAutoDelete(1);
		m_pReverbAreaManager->InitialiseObject();

		sInitBattleManager battleDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Battle Manager"), &String24(g_emptyName)));
		m_pBattleManager = new cBattleManager(&battleDesc);
		m_pBattleManager->GetControl().SetNoAutoDelete(1);
		m_pBattleManager->InitialiseObject();

		sInitFoyerManager foyerDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Foyer Manager"), &String24(g_emptyName)));
		m_pFoyerManager = new cFoyerManager(&foyerDesc);
		m_pFoyerManager->GetControl().SetNoAutoDelete(1);
		m_pFoyerManager->InitialiseObject();

		sInitTextBoxManager textBoxDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Text Box Manager"), &String24(g_emptyName)));
		m_pTextBoxManager = new cTextBoxManager(&textBoxDesc);
		m_pTextBoxManager->GetControl().SetNoAutoDelete(1);
		m_pTextBoxManager->InitialiseObject();

		sInitNPCTextManager npcDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NPC Text Manager"), &String24(g_emptyName)));
		m_pNPCTextManager = new cNPCTextManager(&npcDesc);
		m_pNPCTextManager->GetControl().SetNoAutoDelete(1);
		m_pNPCTextManager->InitialiseObject();

		sInitSecondaryEffectsManager fxDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("SecondaryFX Manager"), &String24(g_emptyName)));
		m_pSecondaryEffectsManager = new cSecondaryEffectsManager(&fxDesc);
		m_pSecondaryEffectsManager->GetControl().SetNoAutoDelete(1);
		m_pSecondaryEffectsManager->InitialiseObject();

		sInitMenuManager menuDesc(sInitCObject(cObjectControl(1, 1, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Menu Manager"), &String24(g_emptyName)));
		m_pMenuManager = new cMenuManager(&menuDesc);
		m_pMenuManager->GetControl().SetNoAutoDelete(1);
		m_pMenuManager->InitialiseObject();

		m_pSpecialCharManager = new cLegoSpecialCharManager;
		m_pSpecialCharManager->Initialise();

		sInitNetworkControl networkDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Network App Layer"), &String24(g_emptyName)));
		m_pNetControl = new cNetworkControl(&networkDesc);
		m_pNetControl->GetControl().SetNoAutoDelete(1);
		m_pNetControl->InitialiseObject();

		m_pDemoManager = new cDemoManager;
		m_pDemoManager->GetControl().SetNoAutoDelete(1);
		m_pDemoManager->InitialiseObject();

		// One record per player, copied out of the game data (0x344 bytes apart from 0x4c).
		sInitLegoRacer** slot = m_pRacerInitData;
		for (int racer = 0; racer < 8; racer++) {
			*slot = new sInitLegoRacer(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("EMPTY"), &String24(g_emptyName)),
				gpRaceData->m_racerData[racer]);
			slot++;
		}

		m_pLoadingScreensManager = new cLoadingScreensManager;
		m_pLoadingScreensManager->Initialise();

		sInitScreenPrint printerDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("ScreenPrinter"), &String24(g_emptyName)));
		m_tools.m_pScreenPrinter = new cScreenPrint(printerDesc);
		m_tools.m_pScreenPrinter->GetControl().SetNoAutoDelete(1);
		m_tools.m_pScreenPrinter->InitialiseObject();

		if (HasCommandLineSwitch("/overdraw")) {
			cApplication::GetApp()->m_drawOverdrawMap = 1;
		}

		RegisterMaterialAnimators();
		m_pEndCredits = new cCredits;
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x407f00
cPauseModeDetector::cPauseModeDetector(sInitCObject* p_desc)
	: cObject(tGeneral, p_desc, 0)
{
}

// FUNCTION: LEGORACERS2 0x407f40
void cGameManager::ShutDownObject()
{
	cCredits* list = m_pEndCredits;
	if (list) {
		list->m_count = 0;
		list->m_active = 0;
		delete list;
	}

	UnregisterMaterialAnimators();
	if (m_tools.m_pScreenPrinter) {
		m_tools.m_pScreenPrinter->ShutDownObject();
		delete m_tools.m_pScreenPrinter;
		m_tools.m_pScreenPrinter = 0;
	}

	if (m_pLoadingScreensManager) {
		m_pLoadingScreensManager->ShutDown();
		delete m_pLoadingScreensManager;
		m_pLoadingScreensManager = 0;
	}

	sInitLegoRacer** record = m_pRacerInitData;
	for (int i = 8; i != 0; i--) {
		if (*record) {
			delete *record;
			*record = 0;
		}

		record++;
	}

	if (m_pDemoManager) {
		m_pDemoManager->ShutDownObject();
		delete m_pDemoManager;
		m_pDemoManager = 0;
	}

	if (m_pNetControl) {
		m_pNetControl->ShutDownObject();
		delete m_pNetControl;
		m_pNetControl = 0;
	}

	if (m_pSpecialCharManager) {
		m_pSpecialCharManager->ShutDown();
		delete m_pSpecialCharManager;
		m_pSpecialCharManager = 0;
	}

	if (m_pMenuManager) {
		m_pMenuManager->ShutDownObject();
		delete m_pMenuManager;
		m_pMenuManager = 0;
	}

	if (m_pSecondaryEffectsManager) {
		m_pSecondaryEffectsManager->ShutDownObject();
		delete m_pSecondaryEffectsManager;
		m_pSecondaryEffectsManager = 0;
	}

	if (m_pNPCTextManager) {
		m_pNPCTextManager->ShutDownObject();
		delete m_pNPCTextManager;
		m_pNPCTextManager = 0;
	}

	if (m_pTextBoxManager) {
		m_pTextBoxManager->ShutDownObject();
		delete m_pTextBoxManager;
		m_pTextBoxManager = 0;
	}

	if (m_pFoyerManager) {
		m_pFoyerManager->ShutDownObject();
		delete m_pFoyerManager;
		m_pFoyerManager = 0;
	}

	if (m_pBattleManager) {
		m_pBattleManager->ShutDownObject();
		delete m_pBattleManager;
		m_pBattleManager = 0;
	}

	if (m_pReverbAreaManager) {
		m_pReverbAreaManager->ShutDownObject();
		delete m_pReverbAreaManager;
		m_pReverbAreaManager = 0;
	}

	if (m_pKillSphereSupervisor) {
		m_pKillSphereSupervisor->ShutDownObject();
		delete m_pKillSphereSupervisor;
		m_pKillSphereSupervisor = 0;
	}

	if (m_pSecondaryManager) {
		m_pSecondaryManager->ShutDownObject();
		delete m_pSecondaryManager;
		m_pSecondaryManager = 0;
	}

	if (m_pStoryManager) {
		m_pStoryManager->ShutDown();
		delete m_pStoryManager;
		m_pStoryManager = 0;
	}

	if (m_pOverlayTextureManager) {
		delete m_pOverlayTextureManager;
		m_pOverlayTextureManager = 0;
	}

	if (m_pBodypartManager) {
		m_pBodypartManager->ShutDownObject();
		delete m_pBodypartManager;
		m_pBodypartManager = 0;
	}

	if (m_pPauseController) {
		delete m_pPauseController;
		m_pPauseController = 0;
	}

	if (m_pPauseDetector) {
		m_pPauseDetector->ShutDownObject();
		delete m_pPauseDetector;
		m_pPauseDetector = 0;
	}

	if (m_pFontManager) {
		m_pFontManager->ShutDown();
		delete m_pFontManager;
	}

	if (m_pLocalisationStringsManager) {
		g_overlayManager.UnregisterLocalisationManager(m_pLocalisationStringsManager);
		m_pLocalisationStringsManager->Destroy();
		delete m_pLocalisationStringsManager;
		m_pLocalisationStringsManager = 0;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4082a0
int cGameManager::UpdateObject(float p_time)
{
	if (!m_initialisedOK) {
		return 0;
	}

	switch (m_gameState) {
	case tGSSecondaries:
		if (m_waiting == 0) {
			m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(0, 0);
			m_pSecondaryManager->Begin();
			m_waiting = 1;
		}

		break;
	case tGSLoadWorld: {
		int ok = 1;
		if (m_pSecondaryManager->m_frontEndStarted) {
			ok = m_pSecondaryManager->DoCDCheck(1);
			if (ok) {
				m_pSecondaryManager->FinishFrontEnd(1);
			}
		}

		if (!ok) {
			break;
		}


		m_pSecondaryManager->SetRaceData();
		if (HasCommandLineSwitch("/foyer")) {
			m_gameState = tGSFoyer;
		}
		else {
			if (HasCommandLineSwitch("/track")) {
				gpRaceData->m_trackID = GetCommandLineSwitchInt("/track");
			}

			eGameStateType mode;
			switch (gpRaceData->m_raceType) {
			case tRaceTypeFoyer:
				mode = tGSFoyer;
				break;
			case tRaceTypeBonusGame:
				mode = tGSBonus;
				break;
			case tRaceTypeBattle:
				mode = tGSBattle;
				break;
			default:
				mode = tGSRace;
				break;
			}

			m_gameState = mode;
		}

		m_waiting = 0;
		LoadWorld();
		unsigned int option = (m_pSecondaryManager->m_pCheatDetector->m_active >> tLegoCheatMirrorMode) & 1;
		gpRenderer->SetMirrored(option);
		gpControlInterface->m_mirrorSteering = option;
		break;
	}
	case tGSDestroyWorld: {
		if (!m_pSecondaryManager->DoCDCheck(1)) {
			break;
		}

		DestroyWorld();
		int next = m_nextWorld;
		if (next >= 0 && next < 5) {
			gpRaceData->m_worldID = next;
			m_nextWorld = -1;
			m_gameState = tGSLoadWorld;
			m_waiting = 0;
		}
		else {
			m_gameState = tGSSecondaries;
			m_waiting = 0;
			gpRenderer->SetMirrored(0);
			gpControlInterface->m_mirrorSteering = 0;
		}

		break;
	}
	case tGSFoyer:
		if (m_waiting == 0) {
			LoadFoyer();
			FUN_inline_GetLoopTimeController()->ResetTimer(0);
			gTheGameManager.SetCamerasActive();
			m_pFoyerManager->Begin();
			m_waiting = 1;
		}

		break;
	case tGSRace: {
		cCredits* list = m_pEndCredits;
		if (list && list->m_active) {
			sCreditsString* it = list->m_items;
			for (int i = 0; i < list->m_count; it++, i++) {
				// original: the text is moved before its pointer is tested for null
				sPoint delta(0.0f, list->m_scrollStep);
				it->m_text->MovePosition(delta);
				cTextString* item = it->m_text;
				int visible;
				if (item) {
					float top = item->m_desc.m_pos.m_y;
					if (item->GetStringHeight() + item->m_desc.m_pos.m_y > list->m_windowMin.m_y && top < list->m_windowMax.m_y) {
						visible = 1;
					}
					else {
						visible = 0;
					}
				}
				else {
					visible = 0;
				}

				item->SetVisibility(visible);
			}

			float bottom;
			sCreditsString* last = &list->m_items[list->m_count - 1];
			if (!last->m_text) {
				bottom = -1.0f;
			}
			else {
				bottom = last->m_text->GetStringHeight() + last->m_text->m_desc.m_pos.m_y;
			}

			if (bottom < list->m_windowMin.m_y) {
				list->Stop();
			}
		}

		if (m_waiting == 0) {
			LoadTrack();
			if (m_pNetControl->m_mode == eNetControlModeNone) {
				m_pRaceManager->m_state = tRaceManagerStateStart;
			}

			m_waiting = 1;
		}

		break;
	}
	case tGSBattle:
		if (m_waiting == 0) {
			LoadTrack();
			FUN_inline_GetLoopTimeController()->ResetTimer(0);
			if (m_pNetControl->m_mode == eNetControlModeNone) {
				m_pBattleManager->m_state = 0;
			}

			m_waiting = 1;
		}

		break;
	case tGSBonus:
		if (m_waiting == 0) {
			LoadTrack();
			FUN_inline_GetLoopTimeController()->ResetTimer(0);
			m_pBonusGameManager->Begin(gpRaceData->m_trackID - 1);
			m_waiting = 1;
		}

		break;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4086a0
void cCredits::Stop()
{
	if (m_active) {
		sCreditsString* item = m_items;
		for (int i = 0; i < m_count; item++, i++) {
			item->m_text->Free();
		}

		m_active = 0;
		m_count = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4086e0
void cGameManager::ReinitialiseObjectsAndManagers()
{
	cObjectList::GetpObjList()->ReInitialiseAllObjects();
	ResetInGameManagers();
	cRandom* random = cRandom::GetRandomWrapper();
	random->m_float0.m_seed = random->m_criticalFloatSeed;
	random->m_int0.m_seed = random->m_criticalIntSeed;
	random->m_criticalEnabled = 1;
}

// FUNCTION: LEGORACERS2 0x408710
void cGameManager::LoadWorld()
{
	gpRenderer->SetVideoRAMScheme(gpGameData->m_vRAMSchemeGame);
	gpRenderer->SetLoadingState(0);
	cLoadingScreensManager* progress = gTheGameManager.m_pLoadingScreensManager;
	progress->Begin(0);
	if (!gpRenderer->SetLoadingState(2)) {
		cSecondaryManager::RequestExitGame();
	}

	progress->Update(1);
	gpRenderer->SetLoadingState(1);
	LoadEverPresentThings(0);
	progress->SetLoadingProgress(0.05f);
	progress->Update(0);
	CreateCameras();
	progress->SetLoadingProgress(0.06f);
	progress->Update(0);
	CreateInGameManagers(0.06f, 0.2f);
	cCinematicDirector::Instance();
	cTriggerManager::Instance();
	progress->SetLoadingProgress(0.21f);
	progress->Update(0);
	m_pWorld = new cLegoWorld(GetWorldName(gpRaceData->m_worldID));
	m_pWorld->InitialiseObject();
	progress->SetLoadingProgress(0.22f);
	progress->Update(0);
	m_loadedWorldID = gpRaceData->m_worldID;
}

// FUNCTION: LEGORACERS2 0x408850
void cGameManager::DestroyWorld()
{
	m_pTextBoxManager->EndAllTextBoxes();
	if (m_pWorld) {
		m_pWorld->ShutDownObject();
		delete m_pWorld;
		m_pWorld = 0;
	}

	cTriggerManager::Delete();
	cCinematicDirector::Delete();
	DestroyInGameManagers();
	DestroyCameras();
	DestroyEverPresentThings(0);
	m_loadedWorldID = -1;
	gpInputSystem->SwitchAllForceFeedback(0);
	cControlData state;
	gpControlInterface->ReadController(this, state, 0, 1);
	cSoundInterface::GetSoundSystem(1)->UpdateSoundSystem(-1);
	cSoundInterface::GetSoundSystem(1)->FlushCache(0);
}

// FUNCTION: LEGORACERS2 0x408910
sFileName& cGameManager::GetWorldName(int p_level)
{
	char name[0x40];

	if (HasCommandLineSwitch("/levelname")) {
		GetForceFeedbackDevice("/levelname", name, 0x40);
	}
	else {
		switch (p_level) {
		case tWorldArctic:
			strcpy(name, "arctic");
			break;
		case tWorldDino:
			strcpy(name, "dino");
			break;
		case tWorldMars:
			strcpy(name, "mars");
			break;
		case tWorldXalax:
			strcpy(name, "carcraze");
			break;
		default:
			strcpy(name, "sandy");
		}
	}

	// static local at 0x55e108 (not a reccmp GLOBAL: D8)
	// ?$S34@?8??GetWorldName@cGameManager@@QAEAAUsFileName@@H@Z@4EA

	// static local at 0x55e060 (not a reccmp GLOBAL: D8)
	// ?WorldName@?8??GetWorldName@cGameManager@@QAEAAUsFileName@@H@Z@4U2@A
	static sFileName WorldName;
	sprintf(WorldName.m_name, "Game Data\\Saved Worlds\\%s.wrl", name);
	return WorldName;
}

// FUNCTION: LEGORACERS2 0x408a10
void cGameManager::CreateCamera(int p_index, const cRect& p_viewport, int p_a, int p_flag)
{
	sInitCObject head(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName));
	sInitCamera desc(head, p_viewport, sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), Vector(0.0f, 0.0f, 0.0f), p_index, 0, 0, 0, 1, 0.01f);

	cCamera* camera = new cCamera(&desc);
	m_pCameras[p_index] = camera;
	camera->InitialiseObject();
	camera->m_cameraIsActive = 0;
	camera->m_viewOverlaysType = p_a;
	if (p_flag) {
		cSoundInterface::GetSoundSystem(1)->ListenerAdd(&camera->m_name, camera);
		camera->m_hasListenerAttached = 1;
	}
	else {
		camera->m_bViewObjects = 0;
	}
}

// The "NoName" object at 0xa0 of the manager is the unique brick list (cLegoUniqueBlocks, vtable 0x52f68c,
// uniquebricks.h); its constructor is inline here (0x408ec2). It was a placeholder class with the
// cObject vtable, so its InitialiseObject never loaded the list (the standalone race crashed building the
// car's bricks from it).

// FUNCTION: LEGORACERS2 0x408bf0
void cGameManager::CreateInGameManagers(float p_start, float p_end)
{
	float span = p_end - p_start;

	sInitEffectsManager effectsDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Effects Manager"), &String24(g_emptyName)));
	m_pEffectsManager = new cEffectsManager(&effectsDesc);
	m_pEffectsManager->GetControl().SetNoAutoDelete(1);
	m_pEffectsManager->InitialiseObject();
	m_pLoadingScreensManager->SetLoadingProgress(span * 0.1f + p_start);
	m_pLoadingScreensManager->Update(0);

	sInitWeaponsManager weaponsDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Weapons Manager"), &String24(g_emptyName)));
	m_pWeaponsManager = new cWeaponsManager(&weaponsDesc);
	m_pWeaponsManager->GetControl().SetNoAutoDelete(1);
	m_pWeaponsManager->InitialiseObject();
	float second = span * 0.2f + p_start;
	m_pLoadingScreensManager->SetLoadingProgress(second);
	m_pLoadingScreensManager->Update(0);

	// original: the address of this STACK array is stored in the object (m_gameData.m_unk0x1e0); nothing in the
	// unique-bricks unit reads +0x1e0 back, so the dangling pointer is never used.
	sBrickCreationWrapper* players[8];
	for (int i = 0; i < 8; i++) {
		players[i] = &gpRaceData->m_racerData[i].m_bricks;
	}

	sInitCObject noNameDesc(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName));
	float bricksOffset = span * 0.7f;
	sInitLegoUniqueBlocks bricks(noNameDesc, players, gpRaceData->m_numberOfRacers, second, bricksOffset + p_start,
		UniqueBrickNamesFile, sFileName(g_emptyName), sFileName(g_emptyName));
	m_pUniqueBlocksManager = new cLegoUniqueBlocks(&bricks);
	m_pUniqueBlocksManager->InitialiseObject();
	m_pNPCTextManager->LoadNPCs(gpRaceData->m_worldID);
	m_pLoadingScreensManager->SetLoadingProgress(span * 0.75f + p_start);
	m_pLoadingScreensManager->Update(0);

	cOverlayTextureManager* list = gTheGameManager.m_pOverlayTextureManager;
	for (int j = 0; j < gpRaceData->m_numberOfRacers; j++) {
		if (gpRaceData->m_racerData[j].m_controlType == tRacerControlHuman) {
			list->LoadPlayerFaceTextures(&gpRaceData->m_racerData[j].m_character);
		}
	}

	m_pLoadingScreensManager->SetLoadingProgress(span * 0.8f + p_start);
	m_pLoadingScreensManager->Update(0);
	m_pBonusGameManager = cBonusGameManager::Build(gpRaceData->m_worldID);
	m_pLoadingScreensManager->SetLoadingProgress(span * 0.9f + p_start);
	m_pLoadingScreensManager->Update(0);

	sInitCObject collDesc(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("CollSFX Manager"), &String24(g_emptyName));
	m_pCollSFXManager = new cCollisionSFXManager(&collDesc);
	m_pCollSFXManager->InitialiseObject();
	m_pLoadingScreensManager->SetLoadingProgress(span + p_start);
	m_pLoadingScreensManager->Update(0);
}

// FUNCTION: LEGORACERS2 0x409180
int cLegoUniqueBlocks::GetObjectSize()
{
	return sizeof(*this);
}

// A 0x14-byte record with an empty out-of-line constructor; only that constructor is left (0x460680,
// one of the original's identical empty functions). Declared here, not in gamemanager.h: an extra
// struct type in that header flips scheduling ties in other units (0x4297d0, 0x446790).
// SIZE 0x14
struct sGmUnk0x24 {
	sGmUnk0x24();

	char m_unk0x00[0x14];
};

// 0x409190 is the shared empty constructor, annotated as sPoint::sPoint (stubs.cpp).
// FUNCTION: LEGORACERS2 0x460680 FOLDED
sGmUnk0x24::sGmUnk0x24()
{
}

// FUNCTION: LEGORACERS2 0x4091a0
void cGameManager::ResetInGameManagers()
{
	if (m_pWeaponsManager) {
		m_pWeaponsManager->InitialiseObject();
	}

	if (m_pEffectsManager) {
		m_pEffectsManager->InitialiseObject();
	}

	m_pEffectsManager->m_pFlameTrails->Reset();
}

// FUNCTION: LEGORACERS2 0x4091e0
void cGameManager::DestroyInGameManagers()
{
	if (m_pCollSFXManager) {
		m_pCollSFXManager->ShutDownObject();
		delete m_pCollSFXManager;
		m_pCollSFXManager = 0;
	}

	if (m_pBonusGameManager) {
		m_pBonusGameManager->ShutDownObject();
		delete m_pBonusGameManager;
		m_pBonusGameManager = 0;
	}

	gTheGameManager.m_pOverlayTextureManager->RemovePlayerFaceTextures(&gpRaceData->m_racerData[0].m_character);
	m_pNPCTextManager->DestroyNPCs(m_loadedWorldID);

	if (m_pUniqueBlocksManager) {
		m_pUniqueBlocksManager->ShutDownObject();
		delete m_pUniqueBlocksManager;
		m_pUniqueBlocksManager = 0;
	}

	if (m_pWeaponsManager) {
		m_pWeaponsManager->ShutDownObject();
		delete m_pWeaponsManager;
		m_pWeaponsManager = 0;
	}

	if (m_pEffectsManager) {
		m_pEffectsManager->ShutDownObject();
		delete m_pEffectsManager;
		m_pEffectsManager = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4092d0
void cGameManager::CreateCameras()
{
	switch (gpRaceData->m_viewportSetup) {
	case tViewportSingle: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(0, cRect(0, 0, fullWidth, fullHeight), tOverlayCameraFull, 1);
		break;
	}
	case tViewportHorizontal: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		CreateCamera(0, cRect(0, 0, width, half), tOverlayCameraSplitscreen1, 1);
		CreateCamera(1, cRect(0, half, width, half), tOverlayCameraSplitscreen2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(2, cRect(0, 0, fullWidth, fullHeight), tOverlayCameraFull, 0);
		break;
	}
	case tViewportVertical: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		CreateCamera(0, cRect(0, 0, half, height), tOverlayCameraSplitscreen1, 1);
		CreateCamera(1, cRect(half, 0, half, height), tOverlayCameraSplitscreen2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(2, cRect(0, 0, fullWidth, fullHeight), tOverlayCameraFull, 0);
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409440
void cGameManager::ResetCameraViewports()
{
	switch (gpRaceData->m_viewportSetup) {
	case tViewportSingle: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_pCameras[0]->SetDimensions(cRect(0, 0, fullWidth, fullHeight));
		break;
	}
	case tViewportHorizontal: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		m_pCameras[0]->SetDimensions(cRect(0, 0, width, half));
		m_pCameras[1]->SetDimensions(cRect(0, half, width, half));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_pCameras[2]->SetDimensions(cRect(0, 0, fullWidth, fullHeight));
		break;
	}
	case tViewportVertical: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		m_pCameras[0]->SetDimensions(cRect(0, 0, half, height));
		m_pCameras[1]->SetDimensions(cRect(half, 0, half, height));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_pCameras[2]->SetDimensions(cRect(0, 0, fullWidth, fullHeight));
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409550
void cGameManager::DestroyCameras()
{
	cCamera** slot = &m_pCameras[2];
	int i = 3;

	do {
		if (*slot) {
			cCamera* camera = *slot;
			if (camera->m_hasListenerAttached) {
				cSoundInterface::GetSoundSystem(1)->ListenerRemove(*slot);
				camera->m_hasListenerAttached = 0;
			}

			camera->ShutDownObject();
			delete camera;
			*slot = 0;
		}

		slot--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4095b0
void cGameManager::SetCamerasActive()
{
	cCamera** slot = m_pCameras;
	for (int i = 0; i < 3; i++, slot++) {
		if (*slot) {
			(*slot)->SetCameraActive();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4095e0
void cGameManager::LoadFoyer()
{
	if (m_pFoyerManager->m_exploreRequested) {
		m_pWorld->LoadLayerMask(String24("Explore"), 1);
	}
	else {
		m_pWorld->LoadLayerMask(String24("Foyer"), 1);
	}
	m_pLoadingScreensManager->SetLoadingProgress(0.25f);
	m_pLoadingScreensManager->Update(0);
	m_pWorld->InitialiseGameObjects(0.25f, 0.8f);

	sInitHUDManager hudDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("HUD Manager"), &String24(g_emptyName)), HUDModeNeitherRaceNorBonusGame);
	m_pHUDManager = new cHUDManager(&hudDesc);
	m_pHUDManager->InitialiseObject();
	cObjectControl* hudFlags = &m_pHUDManager->GetControl();
	hudFlags->SetNoAutoDelete(1);
	m_pLoadingScreensManager->SetLoadingProgress(0.9f);
	m_pLoadingScreensManager->Update(0);
	gpRaceData->m_racerData[0].m_camera = 0;
	gpRaceData->m_pRacer[0] = cLegoRacer::CreateARacer(0);
	m_pFoyerManager->m_racer = gpRaceData->m_pRacer[0];
	m_pLoadingScreensManager->SetLoadingProgress(0.95f);
	m_pLoadingScreensManager->Update(0);
	CachePlayerExpressions(1);
	m_pLoadingScreensManager->SetLoadingProgress(0.97f);
	m_pLoadingScreensManager->Update(0);
	if (!m_pFoyerManager->m_exploreRequested) {
		m_pFoyerManager->LoadJumpPointScripts(m_loadedWorldID);
	}

	cTriggerManager* mode = cTriggerManager::Instance();
	mode->m_unk0x58 = 1;
	mode->m_unk0x5c = gpRaceData->m_pRacer[0];
	m_pLoadingScreensManager->SetLoadingProgress(0.99f);
	m_pLoadingScreensManager->Update(0);
	cFireWorkManager* effects = m_pEffectsManager->m_pFireWorks;
	effects->SwitchFireWorks((int) m_pStoryManager->ShouldFireworksBeOn());
	m_pLoadingScreensManager->SetLoadingProgress(1.0f);
	m_pLoadingScreensManager->Update(0);
	gTheGameManager.m_pLoadingScreensManager->End();
	if (!gpRenderer->SetLoadingState(2)) {
		cSecondaryManager::RequestExitGame();
	}

	ResetCameraViewports();
	gpGameData->m_vRAMSchemeGame = gpRenderer->GetVideoRAMScheme();
	cSoundInterface::GetSoundSystem(1)->UpLoadAllSounds();
	cMemorySystem::GetMemorySys()->FreeSpaceRemaining();
}

// FUNCTION: LEGORACERS2 0x409880
void cGameManager::DestroyFoyer()
{
	if (!m_pFoyerManager->m_exploreMode) {
		m_pFoyerManager->DestroyJumpPointScripts(m_loadedWorldID);
	}

	CachePlayerExpressions(0);
	gpRaceData->m_pRacer[0]->ShutDownObject();
	delete gpRaceData->m_pRacer[0];
	gpRaceData->m_pRacer[0] = 0;
	m_pHUDManager->ShutDownObject();
	delete m_pHUDManager;
	m_pHUDManager = 0;
	m_pWorld->ShutdownGameObjects();
	if (m_pFoyerManager->m_exploreMode) {
		m_pWorld->RemoveLayerMask(String24("Explore"));
	}
	else {
		m_pWorld->RemoveLayerMask(String24("Foyer"));
	}
}


// Track mode setup of the checkpoint supervisor: the lap count and the battle flag (arguments evaluated at the call).
static inline void SetupCpSupervisor(cCheckPointSupervisor* p_cp, int p_laps, int p_battle)
{
	p_cp->m_laps = p_laps;
	p_cp->m_loop = p_battle;
}

// FUNCTION: LEGORACERS2 0x409950
void cGameManager::LoadTrack()
{
	cRandom* random = cRandom::GetRandomWrapper();
	cRandqfloat& floatGen = random->m_float0; // UNSURE-REF: reference local reproduces original order; author intent unverified
	cRandomInt& intGen = random->m_int0; // UNSURE-REF: reference local reproduces original order; author intent unverified
	random->m_criticalFloatSeed = floatGen.m_seed;
	random->m_criticalIntSeed = intGen.m_seed;
	random->m_criticalEnabled = 0;

	if (m_gameState == tGSRace) {
		sInitRaceManager raceDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("Race Manager"), &String24(g_emptyName)));
		m_pRaceManager = new cRaceManager(&raceDesc);
		m_pRaceManager->GetControl().SetNoAutoDelete(1);
		m_pRaceManager->InitialiseObject();
	}

	m_pLoadingScreensManager->SetLoadingProgress(0.23f);
	m_pLoadingScreensManager->Update(0);
	m_pWorld->LoadLayerMask(String24("Static"), 1);
	m_pLoadingScreensManager->SetLoadingProgress(0.24f);
	m_pLoadingScreensManager->Update(0);

	char name[0x14]; // not cleared, as in the original (set for modes 4, 5 and 6)
	if (m_gameState == tGSRace) {
		sprintf(name, "Track %d", gpRaceData->m_trackID);
	}
	else if (m_gameState == tGSBattle) {
		sprintf(name, "Battle");
	}
	else if (m_gameState == tGSBonus) {
		sprintf(name, "Bonus");
	}

	m_pWorld->LoadLayerMask(String24(name), 0);
	m_pLoadingScreensManager->SetLoadingProgress(0.25f);
	m_pLoadingScreensManager->Update(0);
	m_pWorld->InitialiseGameObjects(0.25f, 0.85f);

	sInitHUDManager hudDesc(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("HUD Manager"), &String24(g_emptyName)), HUDModeRace);
	if (m_gameState == tGSBonus) {
		hudDesc.m_mode = HUDModeBonusGame;
	}
	m_pHUDManager = new cHUDManager(&hudDesc);
	m_pHUDManager->InitialiseObject();
	cObjectControl* hudFlags = &m_pHUDManager->GetControl();
	hudFlags->SetNoAutoDelete(1);
	m_pLoadingScreensManager->SetLoadingProgress(0.9f);
	m_pLoadingScreensManager->Update(0);

	if (m_gameState != tGSBattle) {
		String24 aiName("AI Supervisor Bonus");
		if (m_gameState == tGSRace) {
			sprintf(aiName.m_name, "AI Supervisor Track %d", gpRaceData->m_trackID);
		}

		cObject* supervisor = cObject::GetcObject(aiName, 1, 0);
		if (m_pRaceManager) {
			m_pRaceManager->m_aiSupervisor = (cAISupervisor*) supervisor;
		}
	}

	if (m_gameState == tGSRace) {
		String24 cpName;
		sprintf(cpName.m_name, "CP Supervisor Track %d", gpRaceData->m_trackID);
		cCheckPointSupervisor* cp = (cCheckPointSupervisor*) cObject::GetcObject(cpName, 1, 0);
		m_pRaceManager->m_checkPointSupervisor = cp;
		SetupCpSupervisor(cp, gpRaceData->m_numberOfLaps, gpRaceData->m_raceType == tRaceTypeTimeAttack);
		if (gpRaceData->m_raceType == tRaceTypeAdventureRace) {
			gTheGameManager.m_pStoryManager->SetStoryRaceDifficulty();
		}
		else {
			switch (gpRaceData->m_worldID) {
			case tWorldSandyBay:
				gpRaceData->m_currentDifficulty = 0.35f;
				break;
			case tWorldDino:
				gpRaceData->m_currentDifficulty = 0.5f;
				break;
			default:
				gpRaceData->m_currentDifficulty = 0.7f;
				break;
			}
		}
	}

	int humans = 0;
	for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		if (gpRaceData->m_pRacer[i] == 0) {
			if (gpRaceData->m_racerData[i].m_controlType == tRacerControlHuman) {
				gpRaceData->m_racerData[i].m_camera = humans;
				humans++;
			}
			else {
				gpRaceData->m_racerData[i].m_camera = -1;
			}

			gpRaceData->m_pRacer[i] = cLegoRacer::CreateARacer(i);
		}
	}

	m_pLoadingScreensManager->SetLoadingProgress(0.95f);
	m_pLoadingScreensManager->Update(0);
	CachePlayerExpressions(1);
	m_pLoadingScreensManager->SetLoadingProgress(0.98f);
	m_pLoadingScreensManager->Update(0);
	cTriggerManager* mode = cTriggerManager::Instance();
	if (gpRaceData->m_adventureMode != 0) {
		mode->m_unk0x58 = 1;
		mode->m_unk0x5c = gpRaceData->m_pRacer[0];
	}
	else {
		mode->m_unk0x58 = 0;
	}

	cFireWorkManager* effects = m_pEffectsManager->m_pFireWorks;
	effects->SwitchFireWorks((int) m_pStoryManager->ShouldFireworksBeOn());
	if (m_pNetControl->m_mode != eNetControlModeNone) {
		m_pNetControl->LoadingComplete();
	}

	m_pLoadingScreensManager->SetLoadingProgress(1.0f);
	m_pLoadingScreensManager->Update(0);
	gTheGameManager.m_pLoadingScreensManager->End();
	if (!gpRenderer->SetLoadingState(2)) {
		cSecondaryManager::RequestExitGame();
	}

	ResetCameraViewports();
	gpGameData->m_vRAMSchemeGame = gpRenderer->GetVideoRAMScheme();
	if (m_gameState == tGSRace) {
		m_pRaceManager->LoadSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr();
	}

	cSoundInterface::GetSoundSystem(1)->UpLoadAllSounds();
	cMemorySystem::GetMemorySys()->FreeSpaceRemaining();
}

// FUNCTION: LEGORACERS2 0x409e50
void cGameManager::DestroyTrack()
{
	char name[0x14];

	if (m_pRaceManager) {
		m_pRaceManager->RemoveSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr();
	}

	CachePlayerExpressions(0);
	for (int i = gpRaceData->m_numberOfRacers - 1; i >= 0; i--) {
		if (gpRaceData->m_pRacer[i]) {
			gpRaceData->m_pRacer[i]->ShutDownObject();
			if (gpRaceData->m_pRacer[i]->m_ghostCar) {
				operator delete(gpRaceData->m_pRacer[i]->m_ghostCar);
			}

			delete gpRaceData->m_pRacer[i];
			gpRaceData->m_pRacer[i] = 0;
		}
	}

	cSoundInterface::GetSoundSystem(1)->UpdateSoundSystem(-1);
	m_pHUDManager->ShutDownObject();
	delete m_pHUDManager;
	m_pHUDManager = 0;
	m_pWorld->ShutdownGameObjects();

	if (m_gameState == tGSRace) {
		sprintf(name, "Track %d", gpRaceData->m_trackID);
	}
	else if (m_gameState == tGSBattle) {
		sprintf(name, "Battle");
	}
	else {
		sprintf(name, "Bonus");
	}

	m_pWorld->RemoveLayerMask(String24(name));
	m_pWorld->RemoveLayerMask(String24("Static"));
	if (m_pRaceManager) {
		m_pRaceManager->ShutDownObject();
		delete m_pRaceManager;
		m_pRaceManager = 0;
	}
}

// FUNCTION: LEGORACERS2 0x409fc0
void cGameManager::AssignController(cLegoRacer* p_racer)
{
	if (p_racer->m_racerID < 8) {
		gpControlInterface->ReassignController(this, p_racer, p_racer->m_racerID, 0);
	}
}

// FUNCTION: LEGORACERS2 0x409fe0
void cGameManager::UnassignController(cLegoRacer* p_racer)
{
	if (p_racer->m_racerID < 8) {
		gpControlInterface->ReassignController(p_racer, this, 0, p_racer->m_racerID);
	}
}

// FUNCTION: LEGORACERS2 0x40a000
void cGameManager::SetDefaultControllerMappings(sLegoControllerMappings* p_config, eDeviceType p_mode, int p_index)
{
	p_config->m_joystickDeviceIndex = p_index;
	p_config->m_chosenDevice = p_mode;
	p_config->m_analog = 1;

	for (int i = 0; i < 9; i++) {
		p_config->m_joystickButtonMappings[i].m_kind = 0;
		p_config->m_keyboardButtonMappings[i].m_kind = 0;
	}

	for (int j = 0; j < 2; j++) {
		p_config->m_keyboardAxisMappings[j].m_kind = 0;
	}

	p_config->m_joystickButtonMappings[5].m_value = 1;
	p_config->m_joystickButtonMappings[7].m_value = 1;
	p_config->m_joystickButtonMappings[8].m_value = 1;
	p_config->m_joystickButtonMappings[0].m_value = 0;
	p_config->m_joystickButtonMappings[1].m_value = 3;
	p_config->m_joystickButtonMappings[2].m_value = 4;
	p_config->m_joystickButtonMappings[8].m_kind = 1;
	p_config->m_joystickButtonMappings[3].m_value = 6;
	p_config->m_joystickButtonMappings[4].m_value = 7;
	p_config->m_joystickButtonMappings[6].m_value = 2;
	p_config->m_joystickButtonMappings[7].m_kind = 2;

	if (p_index == 0) {
		p_config->m_keyboardAxisMappings[0].m_value = 0xcb;
		p_config->m_keyboardAxisMappings[1].m_value = 0xcd;
		p_config->m_keyboardButtonMappings[0].m_value = 0xc8;
		p_config->m_keyboardButtonMappings[1].m_value = 0x39;
		p_config->m_keyboardButtonMappings[2].m_value = 0xd0;
		p_config->m_keyboardButtonMappings[3].m_value = 2;
		p_config->m_keyboardButtonMappings[4].m_value = 3;
		p_config->m_keyboardButtonMappings[5].m_value = 4;
		p_config->m_keyboardButtonMappings[6].m_value = 5;
		p_config->m_keyboardButtonMappings[7].m_value = 6;
		p_config->m_keyboardButtonMappings[8].m_value = 7;
	}
	else {
		p_config->m_keyboardAxisMappings[0].m_value = 0x4b;
		p_config->m_keyboardAxisMappings[1].m_value = 0x4d;
		p_config->m_keyboardButtonMappings[0].m_value = 0x48;
		p_config->m_keyboardButtonMappings[1].m_value = 0x4c;
		p_config->m_keyboardButtonMappings[2].m_value = 0x50;
		p_config->m_keyboardButtonMappings[3].m_value = 0xd2;
		p_config->m_keyboardButtonMappings[4].m_value = 0xc7;
		p_config->m_keyboardButtonMappings[5].m_value = 0xc9;
		p_config->m_keyboardButtonMappings[6].m_value = 0xd3;
		p_config->m_keyboardButtonMappings[7].m_value = 0xcf;
		p_config->m_keyboardButtonMappings[8].m_value = 0xd1;
	}
}

// FUNCTION: LEGORACERS2 0x40a150
void cGameManager::SetHumanInputRecorded(cLegoRacer* p_racer, int p_value)
{
	if (p_racer->m_racerID < 8) {
		m_pControllers[p_racer->m_racerID]->m_record = p_value;
	}
}


// FUNCTION: LEGORACERS2 0x40a170
void cGameManager::LoadEverPresentThings(int p_a)
{
	m_pFontManager->LoadFonts((eLegoFontMode) (p_a != 0));
	FixUpFonts();
	m_pSpecialCharManager->LoadTextures();
	m_pSecondaryManager->LoadSounds(p_a);
	gTheGameManager.m_pOverlayTextureManager->LoadTextBoxTextures();
	m_pMenuManager->ModeInitialise((eMenuMode) (p_a == 0));
}

// FUNCTION: LEGORACERS2 0x40a1d0
void cGameManager::DestroyEverPresentThings(int p_a)
{
	m_pMenuManager->ModeShutDown((eMenuMode) (p_a == 0));
	gTheGameManager.m_pOverlayTextureManager->RemoveTextBoxTextures();
	m_pSecondaryManager->RemoveSounds();
	m_pSpecialCharManager->UnloadTextures();
	m_pFontManager->DestroyFonts((eLegoFontMode) (p_a != 0));
}

// FUNCTION: LEGORACERS2 0x40a230
void cGameManager::FixUpFonts()
{
	m_pMenuManager->FixUpFonts();
	m_tools.m_pScreenPrinter->FixUpFonts();
}

// FUNCTION: LEGORACERS2 0x40a250
void cGameManager::CachePlayerExpressions(int p_player)
{
	int id = gpRaceData->m_racerData[0].m_character.m_faceID;
	if (id >= 0) {
		for (int i = 0; i < 8; i++) {
			m_pBodypartManager->CacheFace(id, i, p_player);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40a290
void cGameManager::PlayMusic(eMusicType p_track, int p_fade)
{
	if (!HasCommandLineSwitch("/nomusic")) {
		cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
		sFileName path;
		char* base = g_emptyName;
		GetLR2DirectoryPath(&base, 0);

		const char* track;
		switch (p_track) {
		case tMusicWorld:
		case tMusicWorld2:
			switch (gpRaceData->m_worldID) {
			case tWorldArctic:
				track = "arctic";
				break;
			case tWorldDino:
				track = "dino";
				break;
			case tWorldMars:
				track = "mars";
				break;
			case tWorldXalax:
				track = "xalax";
				break;
			default:
				track = "sandybay";
			}
			break;
		case tMusicBonus:
			track = "bonus";
			break;
		default:
			track = "menu";
		}

		sprintf(path.m_name, "%sgame data\\music\\%s", base, track);
		sound->CdStopTrack();
		sound->CdSetStreamingMusic(path.m_name, 1);
		if (p_fade > 0) {
			sound->CdPlayTrack(p_fade);
		}

		float volume = gpGameData->m_musicVolume;
		sound->CdSetVol(volume, volume);
	}
}

// FUNCTION: LEGORACERS2 0x40a3b0
void cGameManager::StopMusic()
{
	cSoundInterface::GetSoundSystem(1)->CdStopTrack();
}

// FUNCTION: LEGORACERS2 0x40a3d0
void cGameManager::SetDefaultPlayerNames()
{
	wchar_t* text;

	m_pLocalisationStringsManager->GetString(0x391, text);
	m_gameData.SetPlayerName(sPlayerName(text), 0);
	m_pLocalisationStringsManager->GetString(0x392, text);
	m_gameData.SetPlayerName(sPlayerName(text), 1);
}

// FUNCTION: LEGORACERS2 0x40a440
void cGameManager::PlayBootVideos()
{
	m_bootVideosPlayed = 1;

	const char* paths[3];
	paths[0] = "Game Data\\Movies\\LEGO splash.mpg";
	paths[1] = "Game Data\\Movies\\ATD splash.mpg";
	paths[2] = "Game Data\\Movies\\LR2 splash.mpg";
	char* base = g_emptyName;
	GetLR2DirectoryPath(&base, 0);

	cPS2SoundInterface* sound = cSoundInterface::GetSoundSystem(1);
	if (!sound->IsSuspended()) {
		sound->Suspend();
	}

	cGmMoviePlayer* player = GetVideoPlayer();
	sFileName path;
	int i;
	const char** name;
	for (i = 0, name = paths; i < 3; i++, name++) {
		sprintf(path.m_name, "%s%s", base, *name);
		player->PlayVideo(path.m_name, i != 0);
	}

	FUN_inline_GetLoopTimeController()->ResetTimer(0);
	sound->Restore();
}

// FUNCTION: LEGORACERS2 0x40a540
int cGameManager::LanguageSetting(int p_set, int* p_language)
{
	HKEY key = 0;
	DWORD disposition = 0;
	int value;
	int ok = 0;

	RegCreateKeyExA(HKEY_CURRENT_USER, g_regKeyUser, 0, 0, 0, KEY_ALL_ACCESS, 0, &key,
					&disposition);
	if (p_set) {
		if (*p_language >= 0 && *p_language < 9) {
			RegSetValueExA(key, g_regValueLanguage, 0, REG_DWORD, (BYTE*) p_language, 4);
			ok = 1;
		}
	}
	else if (disposition == REG_OPENED_EXISTING_KEY) {
		p_set = 4;
		if (RegQueryValueExA(key, g_regValueLanguage, 0, 0, (BYTE*) &value, (DWORD*) &p_set) == 0) {
			*p_language = value;
			if (value >= 0 && value < 9) {
				ok = 1;
			}
		}
	}

	RegCloseKey(key);
	return ok;
}

// FUNCTION: LEGORACERS2 0x40a600
int cGameManager::GetLR2DirectoryPath(char** p_path, int p_cd)
{
	const char* name = g_regValueCDPath;
	if (!p_cd) {
		name = g_regValueMoviesPath;
	}

	HKEY key = 0;
	DWORD disposition = 0;
	int ok;

	RegCreateKeyExA(HKEY_LOCAL_MACHINE, g_regKeyMachine, 0, 0, 0, KEY_ALL_ACCESS, 0, &key,
					&disposition);
	ok = 0;
	if (disposition == REG_OPENED_EXISTING_KEY) {
		DWORD size = 0x100;
		if (RegQueryValueExA(key, name, 0, 0, (BYTE*) g_installFolder, &size) == 0) {
			int length = strlen(g_installFolder);
			if (length > 0 && g_installFolder[length - 1] != '\\') {
				g_installFolder[length] = '\\';
				g_installFolder[length + 1] = 0;
			}

			*p_path = g_installFolder;
			ok = 1;
		}
	}

	RegCloseKey(key);
	return ok;
}

// FUNCTION: LEGORACERS2 0x40a6d0
int cGameManager::CheckCD()
{
	char* base;
	int ok = 0;

	if (gTheGameManager.GetLR2DirectoryPath(&base, 1)) {
		sFileName name;
		sprintf(name.m_name, "%slanguage\\export.Swe", base);
		cFileCat::GetFileCat()->SetFlags(1, 1);
		if (cFile::FileExists(name.m_name)) {
			if (GetPathDriveType(name.m_name) == 4) {
				ok = 1;
			}
		}

		cFileCat::GetFileCat()->SetFlags(1, 0);
	}

	return ok;
}

// FUNCTION: LEGORACERS2 0x40a760
void cGameManager::SetUpPhotoDirectory()
{
	sFileName path;
	GetUserDataPath(path.m_name, 1);
	strcat(path.m_name, "\\Photos");
	SetScreenShotDirectory(&path);
}

// The original imports SHGetFolderPathA from SHFOLDER.dll (the shfolder.h redistributable). VC98's headers
// predate it, so it is declared here; the import library is built from cmake/shfolder/.

// Writes "<My Documents>\Games\LEGO Racers 2" to p_path, creating the two directories when p_create
// is set. 0x8005 is CSIDL_PERSONAL | CSIDL_FLAG_CREATE.
// FUNCTION: LEGORACERS2 0x40a7d0
void cGameManager::GetUserDataPath(char* p_path, int p_create)
{
	SHGetFolderPathA(0, 0x8005, 0, 0, p_path);
	strcat(p_path, "\\Games");
	if (p_create) {
		CreateDirectoryA(p_path, 0);
	}

	strcat(p_path, "\\LEGO Racers 2");
	if (p_create) {
		CreateDirectoryA(p_path, 0);
	}
}

// Empty; called by ForceGameObjectLinking (factoryrefs.cpp); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cGameManager::FUN_00479030()
{
}
