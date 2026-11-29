#include "speedconv.h"
#include "descinit.h"
#include "racestart.h"
#include "gamestatics.h"
#include "cheatinput.h"
#include "gamemgr.h"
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

// ci-ui merge: gamemgr.h placeholders forward to the real classes (inline, so calls name the real functions).
#include "gamenet.h"
#include "aitrack.h"
#include "minifig.h"
#include "materialfx.h"
#include "unk5331f0.h" // (also stubs_g6.h: Instance)
inline void cGmObj0xb8::LoadingComplete() { ((cNetworkControl*) this)->LoadingComplete(); }


// Unit 0x406dd0 - 0x40a870. Compiler-generated static initialisers, in order: 0x406dd0/0x406de0
// (maths.h 2 pi, pi at 0x52f510), 0x406e00, 0x406e30, 0x406e60 (NoName), 0x406e80, 0x406eb0,
// 0x406ed0/0x406ee0 (the description of the manager), 0x406f40 (constructs the manager and
// registers its destructor) and 0x406f80/0x406f90.

// The per-player blocks of the game data are 0x344 bytes apart; their layout is not decoded yet.
static __forceinline int& GmPlayerInt(int p_index, int p_offset)
{
	return *(int*) ((char*) gpRaceData + p_index * 0x344 + p_offset);
}


// Initialised pointers into the manager (+0x130 settings, +0x80ec game state).
// GLOBAL: LEGORACERS2 0x53e3bc
sGameSettings* gpGameData = (sGameSettings*) ((char*) &g_unk0x5543f8 + 0x130);

// GLOBAL: LEGORACERS2 0x53e3c0
sGameState* gpRaceData = (sGameState*) ((char*) &g_unk0x5543f8 + 0x80ec);

// The unit's initialised data is laid out in declaration order (notes/vc6_data_order.md): the language file
// extensions follow the two pointers, and the registry key / value names follow them as char arrays (two keys
// and "Config" are unreferenced; a pooled literal would sit among the functions' strings and would be shared).
// GLOBAL: LEGORACERS2 0x53e3c4
char g_unk0x53e3c4[9][4] = {"dan", "dut", "bri", "ame", "fre", "ger", "ita", "spa", "swe"};

// GLOBAL: LEGORACERS2 0x53e3e8
static char g_unk0x53e3e8[] = "Software\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e410
static char g_unk0x53e410[] = "Software\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e438
static char g_unk0x53e438[] = "Config";
// GLOBAL: LEGORACERS2 0x53e440
static char g_unk0x53e440[] = "Software\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e468
static char g_unk0x53e468[] = "Language";
// GLOBAL: LEGORACERS2 0x53e474
static char g_unk0x53e474[] = "SOFTWARE\\LEGO media\\games\\LEGO Racers 2";
// GLOBAL: LEGORACERS2 0x53e49c
static char g_unk0x53e49c[] = "moviespath";
// GLOBAL: LEGORACERS2 0x53e4a8
static char g_unk0x53e4a8[] = "CDpath";

// The manager's description is built in a stack temporary and then copied (13 dwords) into the
// global: a by-value helper returning a named local.
static inline sObjectDescHeader FUN_inline_ManagerDesc(unsigned int p_flags, const String24& p_name, const String24& p_parentName)
{
	sObjectDescHeader desc(p_flags, p_name, p_parentName);
	return desc;
}

// GLOBAL: LEGORACERS2 0x5542c0
sObjectDescHeader g_unk0x5542c0 = FUN_inline_ManagerDesc(2, String24("Game Manager"), String24(g_unk0x553888));

// GLOBAL: LEGORACERS2 0x5542f4
char g_unk0x5542f4[0x100];

// GLOBAL: LEGORACERS2 0x5543f8
cGameManager g_unk0x5543f8 = cGameManager(&g_unk0x5542c0);

// GLOBAL: LEGORACERS2 0x55dfe0
sFileName g_unk0x55dfe0 = sFileName("Game Data\\Text\\Lego Strings");

// match-only: an empty inline call. The constructor below makes five of them after its members are
// built: they are inline candidate sites (vc6_inlining.md p10) that lower the inline budget of the
// earlier member constructors, so the best-time tables 2 and 3 (sWideSlots) go through the vector
// constructor iterator as in the original, the first stays an inline loop, and sGmInt4 stays inline.
// Exactly five reproduce 0x406fa0 (4 sites: 48.7%, 6: 93.2%). What the original's five were is open
// (hdr22 notes: not the nesting of sGameData, not empty Vector constructors in the brick records).
static inline void FUN_inline_GmCtorSite()
{
}

// FUNCTION: LEGORACERS2 0x406fa0
cGameManager::cGameManager(sObjectDescHeader* p_desc)
	: cObject(9, (sObjectDesc*) p_desc, 0), m_unk0x58(0), m_unk0x5c(0), m_unk0x60(-1), m_unk0x64(0), m_unk0x68(0), m_unk0x6c(0),
	  m_unk0x70(0), m_unk0x74(0), m_unk0x78(0), m_unk0x7c(0), m_unk0x80(0), m_unk0x84(0), m_unk0x88(0),
	  m_unk0x8c(0), m_unk0x90(0), m_unk0x94(0), m_unk0x98(0), m_unk0x9c(0), m_unk0xa0(0), m_unk0xa4(0),
	  m_unk0xac(0), m_unk0xb0(0), m_unk0xb4(0), m_unk0xb8(0), m_unk0xbc(0), m_unk0xc0(0), m_unk0xc4(0),
	  m_unk0xd0(0), m_unk0xd4(0), m_unk0xd8(0), m_unk0xdc(0), m_unk0xe0(-1)
{
	FUN_inline_GmCtorSite(); // match-only (x5, see above)
	FUN_inline_GmCtorSite();
	FUN_inline_GmCtorSite();
	FUN_inline_GmCtorSite();
	FUN_inline_GmCtorSite();
	for (int i = 0; i < 3; i++) {
		m_unk0xe4[i] = 0;
	}
}

// 0x4071a0 is sWideSlot::sWideSlot (inline, gamemgr.h).

// 0x4071d0: scalar deleting destructor (compiler-generated).

// FUNCTION: LEGORACERS2 0x4071f0
sControllerConfig::sControllerConfig()
{
	int* pair = &m_unk0x0c[0][0];
	for (int i = 0; i < 2; i++) {
		pair[0] = 0;
		pair[1] = 0;
		pair += 2;
	}

	pair = &m_unk0x1c[0][0];
	for (int j = 0; j < 9; j++) {
		pair[0] = 0;
		pair[1] = 0;
		pair += 2;
	}

	pair = &m_unk0x64[0][0];
	for (int k = 0; k < 9; k++) {
		pair[0] = 0;
		pair[1] = 0;
		pair += 2;
	}
}

// SYNTHETIC: LEGORACERS2 0x4071d0
// cGameManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x407240
cGameManager::~cGameManager()
{
}

// File-local helpers for InitialiseObject (0x407250).

// The shared empty function 0x479030; the original calls it on some freshly built objects.
inline void FUN_inline_GmEmpty(void* p_this)
{
	((cSecondaryEffectsManager*) p_this)->cSecondaryEffectsManager::Render();
}

// `delete` of an object whose (out-of-line, empty) destructor is the shared function 0x479030.
inline void FUN_inline_GmDelete(void* p_this)
{
	if (p_this) {
		FUN_inline_GmEmpty(p_this);
		operator delete(p_this);
	}
}

// A description whose header is copied in from a temporary (the original builds the header at one
// fixed stack slot and copies it into each of these).
struct sGmHeadDesc {
	sGmHeadDesc(const sObjectDescHeader& p_head) : m_head(p_head) {}

	sObjectDescHeader m_head; // 0x00
};

// The Bodypart Manager's description: the header and the eight part list file names (plain data:
// the original calls no sFileName constructor for them, it copies eight named file names in).
struct sGmBodyDesc {
	sGmBodyDesc(const sObjectDescHeader& p_head, const sFileName& p_0, const sFileName& p_1, const sFileName& p_2,
		const sFileName& p_3, const sFileName& p_4, const sFileName& p_5, const sFileName& p_6, const sFileName& p_7)
		: m_head(p_head)
	{
		*(sFileName*) m_names[0] = p_0;
		*(sFileName*) m_names[1] = p_1;
		*(sFileName*) m_names[2] = p_2;
		*(sFileName*) m_names[3] = p_3;
		*(sFileName*) m_names[4] = p_4;
		*(sFileName*) m_names[5] = p_5;
		*(sFileName*) m_names[6] = p_6;
		*(sFileName*) m_names[7] = p_7;
	}

	sObjectDescHeader m_head;  // 0x00
	char m_names[8][0x80];     // 0x34
};

// FUNCTION: LEGORACERS2 0x407250
void cGameManager::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x64 = FUN_0042af30() == 0;
		if (m_unk0x64 == 0) {
			return;
		}

		FUN_0040a760();
		InitCollisionSystem();
		for (int i = 0; i < 8; i++) {
			gpControlInterface->AssignControls(this, i, 1, 0);
			m_unk0xf0[i] = (cGmCar*) gpControlInterface->GetController(this, i, 0, 1);
		}

		InitialiseGameData();
		FUN_0040abc0();
		InitialiseInitRaceData();
		m_unk0x74 = new cLocalisationStringsManager;
		m_unk0x74->Initialise(&g_unk0x55dfe0, g_unk0x53e3c4, 9);
		m_unk0x74->LoadLocalisationFile(gpGameData->m_language, 0, 0x10);
		g_overlayManager.FUN_004b3880((int) m_unk0x74);
		SetDefaultPlayerNames();
		m_unk0xcc = (cGmObj0xcc*) new cLegoFontManager;
		FUN_inline_GmEmpty(m_unk0xcc);

		sObjectDescHeader pauseDesc(10, String24("Pause Detector"), String24(g_unk0x553888));
		m_unk0x6c = new cPauseDetector((sObjectDesc*) &pauseDesc);
		m_unk0x6c->m_flags |= 0x400000;
		m_unk0x6c->InitialiseObject();
		m_unk0x70 = new cLegoPauseController;
		m_unk0x70->VTable0x00();
		FUN_004af2f0(1)->VTable0x54("host0:..\\");

		sFileName heads("game data\\characters\\heads\\heads.txt");
		sFileName torsos("game data\\characters\\bodies\\torsos.txt");
		sFileName legs("game data\\characters\\bodies\\legs.txt");
		sFileName faces("game data\\characters\\heads\\faces.txt");
		sFileName alienHeads("game data\\Aliens\\alien heads\\heads.txt");
		sFileName alienTorsos("game data\\Aliens\\alien bodies\\torsos.txt");
		sFileName ramaHeads("game data\\Ramas\\rama heads\\heads.txt");
		sFileName ramaTorsos("game data\\Ramas\\Rama bodies\\torsos.txt");
		sGmBodyDesc bodyDesc(sObjectDescHeader(2, String24("Bodypart Manager"), String24(g_unk0x553888)), heads, torsos,
			legs, faces, alienHeads, alienTorsos, ramaHeads, ramaTorsos);
		m_unk0x9c = new cGmObj0x9c(&bodyDesc.m_head, (const sFileName*) bodyDesc.m_names);
		m_unk0x9c->m_flags |= 0x400000;
		m_unk0x9c->InitialiseObject();

		m_unk0x90 = (sUnk0x554488*) new cOverlayTextureManager;
		m_unk0x8c = new cStoryManager;
		FUN_inline_GmEmpty(m_unk0x8c);

		sGmHeadDesc secondaryDesc(sObjectDescHeader(2, String24("Secondary Manager"), String24(g_unk0x553888)));
		m_unk0x78 = new cHudResources((sObjectDesc*) &secondaryDesc);
		m_unk0x78->m_flags |= 0x400000;
		m_unk0x78->InitialiseObject();

		sObjectDescHeader killDesc(2, String24("KillSphereSupervisor"), String24(g_unk0x553888));
		m_unk0xc0 = new cKillSphereSupervisor((sObjectDesc*) &killDesc);
		m_unk0xc0->m_flags |= 0x400000;
		m_unk0xc0->InitialiseObject();

		sObjectDescHeader reverbDesc(10, String24("ReverbManager"), String24(g_unk0x553888));
		m_unk0xc4 = new cReverbAreaManager((sObjectDesc*) &reverbDesc);
		m_unk0xc4->m_flags |= 0x400000;
		m_unk0xc4->InitialiseObject();

		sGmHeadDesc battleDesc(sObjectDescHeader(2, String24("Battle Manager"), String24(g_unk0x553888)));
		m_unk0x80 = new cBattleManager(&battleDesc.m_head);
		m_unk0x80->m_flags |= 0x400000;
		m_unk0x80->InitialiseObject();

		sGmHeadDesc foyerDesc(sObjectDescHeader(2, String24("Foyer Manager"), String24(g_unk0x553888)));
		m_unk0x84 = new cFoyerManager((sObjectDesc*) &foyerDesc);
		m_unk0x84->m_flags |= 0x400000;
		m_unk0x84->InitialiseObject();

		sGmHeadDesc textBoxDesc(sObjectDescHeader(2, String24("Text Box Manager"), String24(g_unk0x553888)));
		m_unk0x94 = new cUnk0x55448c((sObjectDesc*) &textBoxDesc);
		m_unk0x94->m_flags |= 0x400000;
		m_unk0x94->InitialiseObject();

		sGmHeadDesc npcDesc(sObjectDescHeader(2, String24("NPC Text Manager"), String24(g_unk0x553888)));
		m_unk0x98 = new cNPCTextManager((sObjectDesc*) &npcDesc);
		m_unk0x98->m_flags |= 0x400000;
		m_unk0x98->InitialiseObject();

		sGmHeadDesc fxDesc(sObjectDescHeader(2, String24("SecondaryFX Manager"), String24(g_unk0x553888)));
		m_unk0xa8 = new cSecondaryEffectsManager((sObjectDesc*) &fxDesc);
		m_unk0xa8->m_flags |= 0x400000;
		m_unk0xa8->InitialiseObject();

		sGmHeadDesc menuDesc(sObjectDescHeader(10, String24("Menu Manager"), String24(g_unk0x553888)));
		m_unk0xb0 = new cMenuManager((sObjectDesc*) &menuDesc);
		m_unk0xb0->m_flags |= 0x400000;
		m_unk0xb0->InitialiseObject();

		m_unk0xb4 = (cGmObj0xb4*) new cSpecialCharManager;
		m_unk0xb4->VTable0x00();

		sGmHeadDesc networkDesc(sObjectDescHeader(2, String24("Network App Layer"), String24(g_unk0x553888)));
		m_unk0xb8 = (cGmObj0xb8*) new cNetworkControl((sObjectDesc*) &networkDesc);
		m_unk0xb8->m_flags |= 0x400000;
		m_unk0xb8->InitialiseObject();

		m_unk0xc8 = new cDemoManager;
		m_unk0xc8->m_flags |= 0x400000;
		m_unk0xc8->InitialiseObject();

		// One record per player, copied out of the game data (0x344 bytes apart from 0x4c).
		sGmPlayerRec** slot = m_unk0x110;
		for (int offset = 0; offset < 0x1a20; offset += 0x344) {
			*slot = new sGmPlayerRec(sObjectDescHeader(2, String24("EMPTY"), String24(g_unk0x553888)),
				(const int*) ((char*) gpRaceData + offset + 0x4c));
			slot++;
		}

		m_unk0xd4 = new cLoadingScreensManager;
		FUN_inline_GmEmpty(m_unk0xd4);

		sGmHeadDesc printerDesc(sObjectDescHeader(2, String24("ScreenPrinter"), String24(g_unk0x553888)));
		m_unk0x9bdc = new cScreenPrint((sObjectDesc*) &printerDesc);
		m_unk0x9bdc->m_flags |= 0x400000;
		m_unk0x9bdc->InitialiseObject();

		if (FUN_004b4a60("/overdraw")) {
			GetApp()->m_unk0x10 = 1;
		}

		RegisterMaterialAnimators();
		m_unk0xd8 = new cCredits;
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x407f00
cPauseModeDetector::cPauseModeDetector(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0)
{
}

// FUNCTION: LEGORACERS2 0x407f30
int cBodypartManager::VTable0x50()
{
	return 0x49c;
}

// FUNCTION: LEGORACERS2 0x407f40
void cGameManager::ShutDownObject()
{
	cCredits* list = m_unk0xd8;
	if (list) {
		list->m_count = 0;
		list->m_active = 0;
		delete list;
	}

	FUN_0045f6c0();
	if (m_unk0x9bdc) {
		m_unk0x9bdc->ShutDownObject();
		delete m_unk0x9bdc;
		m_unk0x9bdc = 0;
	}

	if (m_unk0xd4) {
		FUN_inline_GmEmpty(m_unk0xd4);
		FUN_inline_GmDelete(m_unk0xd4);
		m_unk0xd4 = 0;
	}

	sGmPlayerRec** record = m_unk0x110;
	for (int i = 8; i != 0; i--) {
		if (*record) {
			delete *record;
			*record = 0;
		}

		record++;
	}

	if (m_unk0xc8) {
		m_unk0xc8->ShutDownObject();
		delete m_unk0xc8;
		m_unk0xc8 = 0;
	}

	if (m_unk0xb8) {
		m_unk0xb8->ShutDownObject();
		delete m_unk0xb8;
		m_unk0xb8 = 0;
	}

	if (m_unk0xb4) {
		m_unk0xb4->VTable0x04();
		delete m_unk0xb4;
		m_unk0xb4 = 0;
	}

	if (m_unk0xb0) {
		m_unk0xb0->ShutDownObject();
		delete m_unk0xb0;
		m_unk0xb0 = 0;
	}

	if (m_unk0xa8) {
		m_unk0xa8->ShutDownObject();
		delete m_unk0xa8;
		m_unk0xa8 = 0;
	}

	if (m_unk0x98) {
		m_unk0x98->ShutDownObject();
		delete m_unk0x98;
		m_unk0x98 = 0;
	}

	if (m_unk0x94) {
		m_unk0x94->ShutDownObject();
		delete m_unk0x94;
		m_unk0x94 = 0;
	}

	if (m_unk0x84) {
		m_unk0x84->ShutDownObject();
		delete m_unk0x84;
		m_unk0x84 = 0;
	}

	if (m_unk0x80) {
		m_unk0x80->ShutDownObject();
		delete m_unk0x80;
		m_unk0x80 = 0;
	}

	if (m_unk0xc4) {
		m_unk0xc4->ShutDownObject();
		delete m_unk0xc4;
		m_unk0xc4 = 0;
	}

	if (m_unk0xc0) {
		m_unk0xc0->ShutDownObject();
		delete m_unk0xc0;
		m_unk0xc0 = 0;
	}

	if (m_unk0x78) {
		m_unk0x78->ShutDownObject();
		delete m_unk0x78;
		m_unk0x78 = 0;
	}

	if (m_unk0x8c) {
		FUN_inline_GmEmpty(m_unk0x8c);
		FUN_inline_GmDelete(m_unk0x8c);
		m_unk0x8c = 0;
	}

	if (m_unk0x90) {
		FUN_inline_GmDelete(m_unk0x90);
		m_unk0x90 = 0;
	}

	if (m_unk0x9c) {
		m_unk0x9c->ShutDownObject();
		delete m_unk0x9c;
		m_unk0x9c = 0;
	}

	if (m_unk0x70) {
		delete m_unk0x70;
		m_unk0x70 = 0;
	}

	if (m_unk0x6c) {
		m_unk0x6c->ShutDownObject();
		delete m_unk0x6c;
		m_unk0x6c = 0;
	}

	if (m_unk0xcc) {
		m_unk0xcc->ShutDown();
		FUN_inline_GmDelete(m_unk0xcc);
	}

	if (m_unk0x74) {
		g_overlayManager.FUN_004b3890((int) m_unk0x74);
		m_unk0x74->Destroy();
		FUN_inline_GmDelete(m_unk0x74);
		m_unk0x74 = 0;
	}

	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4082a0
int cGameManager::VTable0x18(float p_time)
{
	if (!m_unk0x64) {
		return 0;
	}

	switch (m_unk0x58) {
	case 0:
		if (m_unk0x5c == 0) {
			m_unk0xa8->m_unk0x58->ScreenFade(0, 0);
			m_unk0x78->Begin();
			m_unk0x5c = 1;
		}

		break;
	case 1: {
		int ok = 1;
		if (m_unk0x78->m_unk0x64) {
			ok = m_unk0x78->DoCDCheck(1);
			if (ok) {
				m_unk0x78->FinishFrontEnd(1);
			}
		}

		if (!ok) {
			break;
		}


		m_unk0x78->SetRaceData();
		if (FUN_004b4a60("/foyer")) {
			m_unk0x58 = 3;
		}
		else {
			if (FUN_004b4a60("/track")) {
				g_gmData->m_unk0x10 = FUN_004b4b30("/track");
			}

			int mode;
			switch (g_gmData->m_unk0x08) {
			case 7:
				mode = 3;
				break;
			case 4:
				mode = 6;
				break;
			case 3:
				mode = 5;
				break;
			default:
				mode = 4;
				break;
			}

			m_unk0x58 = mode;
		}

		m_unk0x5c = 0;
		LoadWorld();
		unsigned int option = (m_unk0x78->m_unk0x17c->m_active >> 11) & 1;
		((cGmRenderer*) gpRenderer)->VTable0x17c(option);
		gpControlInterface->m_unk0x68 = option;
		break;
	}
	case 2: {
		if (!m_unk0x78->DoCDCheck(1)) {
			break;
		}

		DestroyWorld();
		int next = m_unk0x60;
		if (next >= 0 && next < 5) {
			g_gmData->m_unk0x0c = next;
			m_unk0x60 = -1;
			m_unk0x58 = 1;
			m_unk0x5c = 0;
		}
		else {
			m_unk0x58 = 0;
			m_unk0x5c = 0;
			((cGmRenderer*) gpRenderer)->VTable0x17c(0);
			gpControlInterface->m_unk0x68 = 0;
		}

		break;
	}
	case 3:
		if (m_unk0x5c == 0) {
			LoadFoyer();
			FUN_inline_GetFrameTimer()->ResetTimer(0);
			g_unk0x5543f8.SetCamerasActive();
			m_unk0x84->Begin();
			m_unk0x5c = 1;
		}

		break;
	case 4: {
		cCredits* list = m_unk0xd8;
		if (list && list->m_active) {
			cTextString** it = list->m_items;
			for (int i = 0; i < list->m_count; it++, i++) {
				// original: the text is moved before its pointer is tested for null
				sVec2 delta(0.0f, list->m_unk0x2e8);
				(*it)->MovePosition(&delta);
				cTextString* item = *it;
				int visible;
				if (item) {
					float top = item->m_desc.m_y;
					if (item->GetStringHeight() + item->m_desc.m_y > list->m_unk0x2d8.m_y && top < list->m_unk0x2e0.m_y) {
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
			cTextString** last = &list->m_items[list->m_count - 1];
			if (!*last) {
				bottom = -1.0f;
			}
			else {
				bottom = (*last)->GetStringHeight() + (*last)->m_desc.m_y;
			}

			if (bottom < list->m_unk0x2d8.m_y) {
				list->Stop();
			}
		}

		if (m_unk0x5c == 0) {
			LoadTrack();
			if (m_unk0xb8->m_unk0x5c == 3) {
				m_unk0x7c->m_state = 0;
			}

			m_unk0x5c = 1;
		}

		break;
	}
	case 5:
		if (m_unk0x5c == 0) {
			LoadTrack();
			FUN_inline_GetFrameTimer()->ResetTimer(0);
			if (m_unk0xb8->m_unk0x5c == 3) {
				m_unk0x80->m_state = 0;
			}

			m_unk0x5c = 1;
		}

		break;
	case 6:
		if (m_unk0x5c == 0) {
			LoadTrack();
			FUN_inline_GetFrameTimer()->ResetTimer(0);
			m_unk0xbc->VTable0x54(g_gmData->m_unk0x10 - 1);
			m_unk0x5c = 1;
		}

		break;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4086a0
void cCredits::Stop()
{
	if (m_active) {
		cTextString** item = m_items;
		for (int i = 0; i < m_count; item++, i++) {
			(*item)->Free();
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
	cRandom* random = GetRandomWrapper();
	random->m_float0.m_seed = random->m_unk0x40;
	random->m_int0.m_seed = random->m_unk0x44;
	random->m_unk0x48 = 1;
}

// FUNCTION: LEGORACERS2 0x408710
void cGameManager::LoadWorld()
{
	((cGmRenderer*) gpRenderer)->VTable0x188(gpGameData->m_unk0x218);
	((cGmRenderer*) gpRenderer)->VTable0x08(0);
	cLoadingScreensManager* progress = g_unk0x5544cc;
	progress->Begin(0);
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		RequestExitGame();
	}

	progress->Update(1);
	((cGmRenderer*) gpRenderer)->VTable0x08(1);
	LoadEverPresentThings(0);
	progress->FUN_00502a10(0.05f);
	progress->Update(0);
	FUN_004092d0();
	progress->FUN_00502a10(0.06f);
	progress->Update(0);
	CreateInGameManagers(0.06f, 0.2f);
	cCinematicDirector::Instance();
	FUN_0047e360();
	progress->FUN_00502a10(0.21f);
	progress->Update(0);
	m_unk0xdc = new cLegoWorld(GetWorldName(g_gmData->m_unk0x0c));
	m_unk0xdc->InitialiseObject();
	progress->FUN_00502a10(0.22f);
	progress->Update(0);
	m_unk0xe0 = g_gmData->m_unk0x0c;
}

// FUNCTION: LEGORACERS2 0x408850
void cGameManager::DestroyWorld()
{
	m_unk0x94->FUN_00439030();
	if (m_unk0xdc) {
		m_unk0xdc->ShutDownObject();
		delete m_unk0xdc;
		m_unk0xdc = 0;
	}

	FUN_0047e3b0();
	cCinematicDirector::FUN_0045ba70();
	DestroyInGameManagers();
	DestroyCameras();
	DestroyEverPresentThings(0);
	m_unk0xe0 = -1;
	gpInputSystem->VTable0x00(0);
	sControllerState state;
	gpControlInterface->ReadController(this, &state, 0, 1);
	FUN_004af2f0(1)->VTable0x1c(-1);
	FUN_004af2f0(1)->VTable0x50(0);
}

// FUNCTION: LEGORACERS2 0x408910
char* cGameManager::GetWorldName(int p_level)
{
	char name[0x40];

	if (FUN_004b4a60("/levelname")) {
		FUN_004b4a80("/levelname", name, 0x40);
	}
	else {
		switch (p_level) {
		case 1:
			strcpy(name, "arctic");
			break;
		case 2:
			strcpy(name, "dino");
			break;
		case 3:
			strcpy(name, "mars");
			break;
		case 4:
			strcpy(name, "carcraze");
			break;
		default:
			strcpy(name, "sandy");
		}
	}

	// static local at 0x55e108 (not a reccmp GLOBAL: D8)
	// ?$S34@?8??GetWorldName@cGameManager@@QAEPADH@Z@4EA

	// static local at 0x55e060 (not a reccmp GLOBAL: D8)
	// ?WorldName@?8??GetWorldName@cGameManager@@QAEPADH@Z@4UsFileName@@A
	static sFileName WorldName;
	sprintf(WorldName.m_name, "Game Data\\Saved Worlds\\%s.wrl", name);
	return WorldName.m_name;
}

// The camera description built in one expression: the rotation and position temporaries are alive
// together (separate slots in the original) and the bits go through setters (separate and / or).
struct sGmCameraDescC : public sGmCameraDesc {
	sGmCameraDescC(const sObjectDescHeader& p_head, const sViewport& p_view, const Quaternion& p_rot, const Vector& p_pos)
	{
		*(sObjectDescHeader*) m_head = p_head;
		*(sViewport*) m_viewport = p_view;
		m_rot = p_rot;
		m_pos = p_pos;
	}

	void SetCamera(int p_v) { m_bits.m_camera = p_v; }
	void SetB3(int p_v) { m_bits.m_b3 = p_v; }
	void SetB4(int p_v) { m_bits.m_b4 = p_v; }
	void SetB56(int p_v) { m_bits.m_b56 = p_v; }
	void SetB7(int p_v) { m_bits.m_b7 = p_v; }
};

// FUNCTION: LEGORACERS2 0x408a10
void cGameManager::CreateCamera(int p_index, const sViewport& p_viewport, int p_a, int p_flag)
{
	sObjectDescHeader head(0, String24("NoName"), String24(g_unk0x553888));
	sGmCameraDescC desc(head, p_viewport, sDescQuat(sVec3C(0.0f, 0.0f, 0.0f), 1.0f), sVec3C(0.0f, 0.0f, 0.0f));
	desc.SetCamera(p_index);
	desc.SetB3(0);
	desc.SetB4(0);
	desc.SetB56(0);
	desc.SetB7(1);
	desc.m_unk0x64 = 0.01f;

	cCamera* camera = new cCamera((sCameraDesc*) &desc);
	m_unk0xe4[p_index] = camera;
	camera->InitialiseObject();
	camera->m_unk0x1c0 = 0;
	camera->m_unk0x1c8 = p_a;
	if (p_flag) {
		FUN_004af2f0(1)->VTable0x70(&camera->m_name, camera);
		camera->m_unk0x34c = 1;
	}
	else {
		camera->m_unk0x1cc = 0;
	}
}

// The "NoName" object at 0xa0 of the manager is the unique brick list (cLegoUniqueBlocks, vtable 0x52f68c,
// uniquebricks.h); its constructor is inline here (0x408ec2). It was a placeholder class with the
// cObject vtable, so its InitialiseObject never loaded the list (the standalone race crashed building the
// car's bricks from it).

// The brick list's description: the header copied in from a temporary, then sUniqueBricksInit as plain
// data (the original calls no sFileName constructor for the copies; 0x4297d0 builds the same block).
struct sGmBricksDesc {
	sGmBricksDesc(const sObjectDescHeader& p_head, void** p_players, int p_count, float p_second, float p_scale,
		const sFileName& p_0, const sFileName& p_1, const sFileName& p_2)
		: m_head(p_head)
	{
		*(sFileName*) m_name0x60 = p_0;
		*(sFileName*) m_name0xe0 = p_1;
		*(sFileName*) m_name0x160 = p_2;
		m_unk0x1e0 = p_players;
		m_unk0x1e4 = p_count;
		m_unk0x1e8 = 0;
		m_unk0x1ec = 0;
		m_unk0x1f0 = 0;
		m_useCollision = 0;
		m_unk0x279fc = p_second;
		m_unk0x27a00 = p_scale;
	}

	sObjectDescHeader m_head; // 0x00
	char m_name0x60[0x80];    // 0x34
	char m_name0xe0[0x80];    // 0xb4
	char m_name0x160[0x80];   // 0x134
	void** m_unk0x1e0;        // 0x1b4
	int m_unk0x1e4;           // 0x1b8
	void** m_unk0x1e8;        // 0x1bc
	int m_unk0x1ec;           // 0x1c0
	int m_unk0x1f0;           // 0x1c4
	int m_useCollision;       // 0x1c8
	float m_unk0x279fc;       // 0x1cc
	float m_unk0x27a00;       // 0x1d0
};

// FUNCTION: LEGORACERS2 0x408bf0
void cGameManager::CreateInGameManagers(float p_a, float p_b)
{
	float span = p_b - p_a;

	sGmHeadDesc effectsDesc(sObjectDescHeader(2, String24("Effects Manager"), String24(g_unk0x553888)));
	m_unk0xa4 = new cEffectsManager((sObjectDesc*) &effectsDesc);
	m_unk0xa4->m_flags |= 0x400000;
	m_unk0xa4->InitialiseObject();
	m_unk0xd4->FUN_00502a10(span * 0.1f + p_a);
	m_unk0xd4->Update(0);

	sGmHeadDesc weaponsDesc(sObjectDescHeader(2, String24("Weapons Manager"), String24(g_unk0x553888)));
	m_unk0xac = new cWeaponsManager((sObjectDesc*) &weaponsDesc);
	m_unk0xac->m_flags |= 0x400000;
	m_unk0xac->InitialiseObject();
	float second = span * 0.2f + p_a;
	m_unk0xd4->FUN_00502a10(second);
	m_unk0xd4->Update(0);

	// original: the address of this STACK array is stored in the object (m_unk0x1e0); nothing in the
	// unique-bricks unit reads +0x1e0 back, so the dangling pointer is never used.
	int* players[8];
	for (int i = 0; i < 8; i++) {
		players[i] = (int*) ((char*) gpRaceData + 0x6c + i * 0x344);
	}

	sObjectDescHeader noNameDesc(2, String24("NoName"), String24(g_unk0x553888));
	float bricksOffset = span * 0.7f;
	sGmBricksDesc bricks(noNameDesc, (void**) players, g_gmData->m_unk0x18, second, bricksOffset + p_a,
		UniqueBrickNamesFile, sFileName(g_unk0x553888), sFileName(g_unk0x553888));
	m_unk0xa0 = new cLegoUniqueBlocks((sObjectDesc*) &bricks, (sUniqueBricksInit*) bricks.m_name0x60);
	m_unk0xa0->InitialiseObject();
	m_unk0x98->LoadNPCs(g_gmData->m_unk0x0c);
	m_unk0xd4->FUN_00502a10(span * 0.75f + p_a);
	m_unk0xd4->Update(0);

	sUnk0x554488* list = g_unk0x554488;
	for (int j = 0; j < g_gmData->m_unk0x18; j++) {
		if (GmPlayerInt(j, 0x58) == 1) {
			list->FUN_00435b40((char*) gpRaceData + j * 0x344 + 0x370);
		}
	}

	m_unk0xd4->FUN_00502a10(span * 0.8f + p_a);
	m_unk0xd4->Update(0);
	m_unk0xbc = (cGmObj0xbc*) FUN_00496760(g_gmData->m_unk0x0c);
	m_unk0xd4->FUN_00502a10(span * 0.9f + p_a);
	m_unk0xd4->Update(0);

	sObjectDescHeader collDesc(2, String24("CollSFX Manager"), String24(g_unk0x553888));
	m_unk0xd0 = new cCollisionSFXManager((sObjectDesc*) &collDesc);
	m_unk0xd0->InitialiseObject();
	m_unk0xd4->FUN_00502a10(span + p_a);
	m_unk0xd4->Update(0);
}

// FUNCTION: LEGORACERS2 0x409180
int cLegoUniqueBlocks::VTable0x50()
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

// 0x409190 is the shared empty constructor, annotated as sVec2::sVec2 (stubs.cpp).
// FUNCTION: LEGORACERS2 0x460680 FOLDED
sGmUnk0x24::sGmUnk0x24()
{
}

// FUNCTION: LEGORACERS2 0x4091a0
void cGameManager::ResetInGameManagers()
{
	if (m_unk0xac) {
		m_unk0xac->InitialiseObject();
	}

	if (m_unk0xa4) {
		m_unk0xa4->InitialiseObject();
	}

	m_unk0xa4->m_unk0x88->Reset();
}

// FUNCTION: LEGORACERS2 0x4091e0
void cGameManager::DestroyInGameManagers()
{
	if (m_unk0xd0) {
		m_unk0xd0->ShutDownObject();
		delete m_unk0xd0;
		m_unk0xd0 = 0;
	}

	if (m_unk0xbc) {
		m_unk0xbc->ShutDownObject();
		delete m_unk0xbc;
		m_unk0xbc = 0;
	}

	g_unk0x554488->RemovePlayerFaceTextures(&g_gmData->m_unk0x370);
	m_unk0x98->DestroyNPCs(m_unk0xe0);

	if (m_unk0xa0) {
		m_unk0xa0->ShutDownObject();
		delete m_unk0xa0;
		m_unk0xa0 = 0;
	}

	if (m_unk0xac) {
		m_unk0xac->ShutDownObject();
		delete m_unk0xac;
		m_unk0xac = 0;
	}

	if (m_unk0xa4) {
		m_unk0xa4->ShutDownObject();
		delete m_unk0xa4;
		m_unk0xa4 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4092d0
void cGameManager::FUN_004092d0()
{
	switch (g_gmData->m_unk0x1c) {
	case 0: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(0, sViewport(0, 0, fullWidth, fullHeight), 0, 1);
		break;
	}
	case 1: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		CreateCamera(0, sViewport(0, 0, width, half), 1, 1);
		CreateCamera(1, sViewport(0, half, width, half), 2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(2, sViewport(0, 0, fullWidth, fullHeight), 0, 0);
		break;
	}
	case 2: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		CreateCamera(0, sViewport(0, 0, half, height), 1, 1);
		CreateCamera(1, sViewport(half, 0, half, height), 2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		CreateCamera(2, sViewport(0, 0, fullWidth, fullHeight), 0, 0);
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409440
void cGameManager::ResetCameraViewports()
{
	switch (g_gmData->m_unk0x1c) {
	case 0: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[0]->SetDimensions(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	case 1: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		m_unk0xe4[0]->SetDimensions(sViewport(0, 0, width, half));
		m_unk0xe4[1]->SetDimensions(sViewport(0, half, width, half));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[2]->SetDimensions(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	case 2: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		m_unk0xe4[0]->SetDimensions(sViewport(0, 0, half, height));
		m_unk0xe4[1]->SetDimensions(sViewport(half, 0, half, height));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[2]->SetDimensions(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409550
void cGameManager::DestroyCameras()
{
	cCamera** slot = &m_unk0xe4[2];
	int i = 3;

	do {
		if (*slot) {
			cCamera* camera = *slot;
			if (camera->m_unk0x34c) {
				FUN_004af2f0(1)->VTable0x74(*slot);
				camera->m_unk0x34c = 0;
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
	cCamera** slot = m_unk0xe4;
	for (int i = 0; i < 3; i++, slot++) {
		if (*slot) {
			(*slot)->SetCameraActive();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4095e0
void cGameManager::LoadFoyer()
{
	if (m_unk0x84->m_unk0xe8) {
		m_unk0xdc->LoadLayerMask(String24("Explore"), 1);
	}
	else {
		m_unk0xdc->LoadLayerMask(String24("Foyer"), 1);
	}
	m_unk0xd4->FUN_00502a10(0.25f);
	m_unk0xd4->Update(0);
	m_unk0xdc->InitialiseGameObjects(0.25f, 0.8f);

	sGmHudDesc hudDesc(sObjectDescHeader(2, String24("HUD Manager"), String24(g_unk0x553888)), 2);
	m_unk0x88 = new cHUDManager((sObjectDesc*) &hudDesc);
	m_unk0x88->InitialiseObject();
	unsigned int* hudFlags = &m_unk0x88->m_flags;
	*hudFlags |= 0x400000;
	m_unk0xd4->FUN_00502a10(0.9f);
	m_unk0xd4->Update(0);
	GmPlayerInt(0, 0x5c) = 0;
	g_gmData->m_unk0x28[0] = (cGmPlayer*) FUN_004487b0(0);
	m_unk0x84->m_unk0x64 = (cFoyerTarget*) g_gmData->m_unk0x28[0];
	m_unk0xd4->FUN_00502a10(0.95f);
	m_unk0xd4->Update(0);
	CachePlayerExpressions(1);
	m_unk0xd4->FUN_00502a10(0.97f);
	m_unk0xd4->Update(0);
	if (!m_unk0x84->m_unk0xe8) {
		m_unk0x84->LoadJumpPointScripts(m_unk0xe0);
	}

	cGmObj0x47e360* mode = (cGmObj0x47e360*) FUN_0047e360();
	mode->m_unk0x58 = 1;
	mode->m_unk0x5c = g_gmData->m_unk0x28[0];
	m_unk0xd4->FUN_00502a10(0.99f);
	m_unk0xd4->Update(0);
	cFireWorkManager* effects = m_unk0xa4->m_unk0x80;
	effects->SwitchFireWorks((int) m_unk0x8c->ShouldFireworksBeOn());
	m_unk0xd4->FUN_00502a10(1.0f);
	m_unk0xd4->Update(0);
	g_unk0x5544cc->End();
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		RequestExitGame();
	}

	ResetCameraViewports();
	gpGameData->m_unk0x218 = ((cGmRenderer*) gpRenderer)->VTable0x184();
	FUN_004af2f0(1)->VTable0x38();
	cMemorySystem::GetMemorySys()->FreeSpaceRemaining();
}

// FUNCTION: LEGORACERS2 0x409880
void cGameManager::DestroyFoyer()
{
	if (!m_unk0x84->m_unk0xe4) {
		m_unk0x84->DestroyJumpPointScripts(m_unk0xe0);
	}

	CachePlayerExpressions(0);
	g_gmData->m_unk0x28[0]->ShutDownObject();
	delete g_gmData->m_unk0x28[0];
	g_gmData->m_unk0x28[0] = 0;
	m_unk0x88->ShutDownObject();
	delete m_unk0x88;
	m_unk0x88 = 0;
	m_unk0xdc->ShutdownGameObjects();
	if (m_unk0x84->m_unk0xe4) {
		m_unk0xdc->RemoveLayerMask(String24("Explore"));
	}
	else {
		m_unk0xdc->RemoveLayerMask(String24("Foyer"));
	}
}

// The Race Manager's description: the header copied in by value (the original builds the header
// in a temporary and copies it).
struct sGmRaceDesc {
	sGmRaceDesc(const sObjectDescHeader& p_head) : m_head(p_head) {}

	sObjectDescHeader m_head; // 0x00
};

// FUNCTION: LEGORACERS2 0x409950
void cGameManager::LoadTrack()
{
	cRandom* random = GetRandomWrapper();
	random->m_unk0x40 = random->m_float0.m_seed;
	random->m_unk0x44 = random->m_int0.m_seed;
	random->m_unk0x48 = 0;

	if (m_unk0x58 == 4) {
		sGmRaceDesc raceDesc(sObjectDescHeader(2, String24("Race Manager"), String24(g_unk0x553888)));
		m_unk0x7c = new cGmObj0x7c(&raceDesc.m_head);
		m_unk0x7c->m_flags |= 0x400000;
		m_unk0x7c->InitialiseObject();
	}

	m_unk0xd4->FUN_00502a10(0.23f);
	m_unk0xd4->Update(0);
	m_unk0xdc->LoadLayerMask(String24("Static"), 1);
	m_unk0xd4->FUN_00502a10(0.24f);
	m_unk0xd4->Update(0);

	char name[0x14]; // not cleared, as in the original (set for modes 4, 5 and 6)
	if (m_unk0x58 == 4) {
		sprintf(name, "Track %d", g_gmData->m_unk0x10);
	}
	else if (m_unk0x58 == 5) {
		sprintf(name, "Battle");
	}
	else if (m_unk0x58 == 6) {
		sprintf(name, "Bonus");
	}

	m_unk0xdc->LoadLayerMask(String24(name), 0);
	m_unk0xd4->FUN_00502a10(0.25f);
	m_unk0xd4->Update(0);
	m_unk0xdc->InitialiseGameObjects(0.25f, 0.85f);

	sGmHudDesc hudDesc(sObjectDescHeader(2, String24("HUD Manager"), String24(g_unk0x553888)), 0);
	if (m_unk0x58 == 6) {
		hudDesc.m_mode = 1;
	}
	m_unk0x88 = new cHUDManager((sObjectDesc*) &hudDesc);
	m_unk0x88->InitialiseObject();
	unsigned int* hudFlags = &m_unk0x88->m_flags;
	*hudFlags |= 0x400000;
	m_unk0xd4->FUN_00502a10(0.9f);
	m_unk0xd4->Update(0);

	if (m_unk0x58 != 5) {
		String24 aiName("AI Supervisor Bonus");
		if (m_unk0x58 == 4) {
			sprintf(aiName.m_name, "AI Supervisor Track %d", g_gmData->m_unk0x10);
		}

		cObject* supervisor = FUN_004a37f0(&aiName, 1, 0);
		if (m_unk0x7c) {
			m_unk0x7c->m_unk0x68 = (cAIManager*) supervisor;
		}
	}

	if (m_unk0x58 == 4) {
		String24 cpName;
		sprintf(cpName.m_name, "CP Supervisor Track %d", g_gmData->m_unk0x10);
		cGmCpSupervisor* cp = (cGmCpSupervisor*) FUN_004a37f0(&cpName, 1, 0);
		m_unk0x7c->m_unk0x64 = (cCheckPointSupervisor*) cp;
		int type = g_gmData->m_unk0x08;
		cp->m_unk0x60 = g_gmData->m_unk0x14;
		cp->m_unk0x64 = (type == 5);
		if (g_gmData->m_unk0x08 == 6) {
			g_unk0x554484->SetStoryRaceDifficulty();
		}
		else {
			switch (g_gmData->m_unk0x0c) {
			case 0:
				g_gmData->m_unk0x20 = 0.35f;
				break;
			case 2:
				g_gmData->m_unk0x20 = 0.5f;
				break;
			default:
				g_gmData->m_unk0x20 = 0.7f;
				break;
			}
		}
	}

	int humans = 0;
	for (int i = 0; i < g_gmData->m_unk0x18; i++) {
		if (g_gmData->m_unk0x28[i] == 0) {
			if (GmPlayerInt(i, 0x58) == 1) {
				GmPlayerInt(i, 0x5c) = humans;
				humans++;
			}
			else {
				GmPlayerInt(i, 0x5c) = -1;
			}

			g_gmData->m_unk0x28[i] = (cGmPlayer*) FUN_004487b0(i);
		}
	}

	m_unk0xd4->FUN_00502a10(0.95f);
	m_unk0xd4->Update(0);
	CachePlayerExpressions(1);
	m_unk0xd4->FUN_00502a10(0.98f);
	m_unk0xd4->Update(0);
	cGmObj0x47e360* mode = (cGmObj0x47e360*) FUN_0047e360();
	if (g_gmData->m_unk0x04 != 0) {
		mode->m_unk0x58 = 1;
		mode->m_unk0x5c = g_gmData->m_unk0x28[0];
	}
	else {
		mode->m_unk0x58 = 0;
	}

	cFireWorkManager* effects = m_unk0xa4->m_unk0x80;
	effects->SwitchFireWorks((int) m_unk0x8c->ShouldFireworksBeOn());
	if (m_unk0xb8->m_unk0x5c != 3) {
		m_unk0xb8->LoadingComplete();
	}

	m_unk0xd4->FUN_00502a10(1.0f);
	m_unk0xd4->Update(0);
	g_unk0x5544cc->End();
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		RequestExitGame();
	}

	ResetCameraViewports();
	gpGameData->m_unk0x218 = ((cGmRenderer*) gpRenderer)->VTable0x184();
	if (m_unk0x58 == 4) {
		m_unk0x7c->FUN_0040eb40();
	}

	FUN_004af2f0(1)->VTable0x38();
	cMemorySystem::GetMemorySys()->FreeSpaceRemaining();
}

// FUNCTION: LEGORACERS2 0x409e50
void cGameManager::DestroyTrack()
{
	char name[0x14];

	if (m_unk0x7c) {
		m_unk0x7c->FUN_0040eb50();
	}

	CachePlayerExpressions(0);
	for (int i = g_gmData->m_unk0x18 - 1; i >= 0; i--) {
		if (g_gmData->m_unk0x28[i]) {
			g_gmData->m_unk0x28[i]->ShutDownObject();
			if (g_gmData->m_unk0x28[i]->m_unk0x11c) {
				operator delete(g_gmData->m_unk0x28[i]->m_unk0x11c);
			}

			delete g_gmData->m_unk0x28[i];
			g_gmData->m_unk0x28[i] = 0;
		}
	}

	FUN_004af2f0(1)->VTable0x1c(-1);
	m_unk0x88->ShutDownObject();
	delete m_unk0x88;
	m_unk0x88 = 0;
	m_unk0xdc->ShutdownGameObjects();

	if (m_unk0x58 == 4) {
		sprintf(name, "Track %d", g_gmData->m_unk0x10);
	}
	else if (m_unk0x58 == 5) {
		sprintf(name, "Battle");
	}
	else {
		sprintf(name, "Bonus");
	}

	m_unk0xdc->RemoveLayerMask(String24(name));
	m_unk0xdc->RemoveLayerMask(String24("Static"));
	if (m_unk0x7c) {
		m_unk0x7c->ShutDownObject();
		delete m_unk0x7c;
		m_unk0x7c = 0;
	}
}

// FUNCTION: LEGORACERS2 0x409fc0
void cGameManager::AssignController(cGmPlayerObj* p_obj)
{
	if (p_obj->m_unk0x58 < 8) {
		gpControlInterface->ReassignController(this, p_obj, p_obj->m_unk0x58, 0);
	}
}

// FUNCTION: LEGORACERS2 0x409fe0
void cGameManager::UnassignController(cGmPlayerObj* p_obj)
{
	if (p_obj->m_unk0x58 < 8) {
		gpControlInterface->ReassignController(p_obj, this, 0, p_obj->m_unk0x58);
	}
}

// FUNCTION: LEGORACERS2 0x40a000
void cGameManager::SetDefaultControllerMappings(sControllerConfig* p_config, eDeviceType p_mode, int p_index)
{
	p_config->m_unk0x00 = p_index;
	p_config->m_mode = p_mode;
	p_config->m_unk0x08 = 1;

	for (int i = 0; i < 9; i++) {
		p_config->m_unk0x64[i][0] = 0;
		p_config->m_unk0x1c[i][0] = 0;
	}

	for (int j = 0; j < 2; j++) {
		p_config->m_unk0x0c[j][0] = 0;
	}

	p_config->m_unk0x64[5][1] = 1;
	p_config->m_unk0x64[7][1] = 1;
	p_config->m_unk0x64[8][1] = 1;
	p_config->m_unk0x64[0][1] = 0;
	p_config->m_unk0x64[1][1] = 3;
	p_config->m_unk0x64[2][1] = 4;
	p_config->m_unk0x64[8][0] = 1;
	p_config->m_unk0x64[3][1] = 6;
	p_config->m_unk0x64[4][1] = 7;
	p_config->m_unk0x64[6][1] = 2;
	p_config->m_unk0x64[7][0] = 2;

	if (p_index == 0) {
		p_config->m_unk0x0c[0][1] = 0xcb;
		p_config->m_unk0x0c[1][1] = 0xcd;
		p_config->m_unk0x1c[0][1] = 0xc8;
		p_config->m_unk0x1c[1][1] = 0x39;
		p_config->m_unk0x1c[2][1] = 0xd0;
		p_config->m_unk0x1c[3][1] = 2;
		p_config->m_unk0x1c[4][1] = 3;
		p_config->m_unk0x1c[5][1] = 4;
		p_config->m_unk0x1c[6][1] = 5;
		p_config->m_unk0x1c[7][1] = 6;
		p_config->m_unk0x1c[8][1] = 7;
	}
	else {
		p_config->m_unk0x0c[0][1] = 0x4b;
		p_config->m_unk0x0c[1][1] = 0x4d;
		p_config->m_unk0x1c[0][1] = 0x48;
		p_config->m_unk0x1c[1][1] = 0x4c;
		p_config->m_unk0x1c[2][1] = 0x50;
		p_config->m_unk0x1c[3][1] = 0xd2;
		p_config->m_unk0x1c[4][1] = 0xc7;
		p_config->m_unk0x1c[5][1] = 0xc9;
		p_config->m_unk0x1c[6][1] = 0xd3;
		p_config->m_unk0x1c[7][1] = 0xcf;
		p_config->m_unk0x1c[8][1] = 0xd1;
	}
}

// FUNCTION: LEGORACERS2 0x40a150
void cGameManager::SetHumanInputRecorded(cGmPlayerObj* p_obj, int p_value)
{
	if (p_obj->m_unk0x58 < 8) {
		m_unk0xf0[p_obj->m_unk0x58]->m_unk0x170 = p_value;
	}
}

// FUNCTION: LEGORACERS2 0x40a170
void cGameManager::LoadEverPresentThings(int p_a)
{
	m_unk0xcc->LoadFonts(p_a != 0);
	FixUpFonts();
	m_unk0xb4->LoadTextures();
	m_unk0x78->LoadSounds(p_a);
	g_unk0x554488->LoadTextBoxTextures();
	m_unk0xb0->ModeInitialise(p_a == 0);
}

// FUNCTION: LEGORACERS2 0x40a1d0
void cGameManager::DestroyEverPresentThings(int p_a)
{
	m_unk0xb0->ModeShutDown(p_a == 0);
	g_unk0x554488->RemoveTextBoxTextures();
	m_unk0x78->RemoveSounds();
	m_unk0xb4->UnloadTextures();
	m_unk0xcc->DestroyFonts(p_a != 0);
}

// FUNCTION: LEGORACERS2 0x40a230
void cGameManager::FixUpFonts()
{
	m_unk0xb0->FixUpFonts();
	m_unk0x9bdc->FixUpFonts();
}

// FUNCTION: LEGORACERS2 0x40a250
void cGameManager::CachePlayerExpressions(int p_a)
{
	int id = g_gmData->m_unk0x374;
	if (id >= 0) {
		for (int i = 0; i < 8; i++) {
			m_unk0x9c->CacheFace(id, i, p_a);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40a290
void cGameManager::PlayMusic(int p_a, int p_b)
{
	if (!FUN_004b4a60("/nomusic")) {
		cPS2SoundInterface* sound = FUN_004af2f0(1);
		sFileName path;
		char* base = g_unk0x553888;
		GetLR2DirectoryPath(&base, 0);

		const char* track;
		switch (p_a) {
		case 1:
		case 4:
			switch (g_gmData->m_unk0x0c) {
			case 1:
				track = "arctic";
				break;
			case 2:
				track = "dino";
				break;
			case 3:
				track = "mars";
				break;
			case 4:
				track = "xalax";
				break;
			default:
				track = "sandybay";
			}
			break;
		case 3:
			track = "bonus";
			break;
		default:
			track = "menu";
		}

		sprintf(path.m_name, "%sgame data\\music\\%s", base, track);
		sound->VTable0x60();
		sound->VTable0x58(path.m_name, 1);
		if (p_b > 0) {
			sound->VTable0x5c(p_b);
		}

		float volume = gpGameData->m_musicVolume;
		sound->VTable0x68(volume, volume);
	}
}

// FUNCTION: LEGORACERS2 0x40a3b0
void cGameManager::StopMusic()
{
	FUN_004af2f0(1)->VTable0x60();
}

// FUNCTION: LEGORACERS2 0x40a3d0
void cGameManager::SetDefaultPlayerNames()
{
	wchar_t* text;
	sPlayerName name;

	m_unk0x74->GetString(0x391, &text);
	m_unk0x130.SetPlayerName(name.FUN_0040af30(text), 0);
	m_unk0x74->GetString(0x392, &text);
	m_unk0x130.SetPlayerName(name.FUN_0040af30(text), 1);
}

// FUNCTION: LEGORACERS2 0x40a440
void cGameManager::PlayBootVideos()
{
	m_unk0x68 = 1;

	const char* paths[3];
	paths[0] = "Game Data\\Movies\\LEGO splash.mpg";
	paths[1] = "Game Data\\Movies\\ATD splash.mpg";
	paths[2] = "Game Data\\Movies\\LR2 splash.mpg";
	char* base = g_unk0x553888;
	GetLR2DirectoryPath(&base, 0);

	cPS2SoundInterface* sound = FUN_004af2f0(1);
	if (!sound->IsSuspended()) {
		sound->Suspend();
	}

	cGmMoviePlayer* player = FUN_0049a390();
	sFileName path;
	int i;
	const char** name;
	for (i = 0, name = paths; i < 3; i++, name++) {
		sprintf(path.m_name, "%s%s", base, *name);
		player->VTable0x00(path.m_name, i != 0);
	}

	FUN_inline_GetFrameTimer()->ResetTimer(0);
	sound->Restore();
}

// FUNCTION: LEGORACERS2 0x40a540
int cGameManager::FUN_0040a540(int p_set, int* p_language)
{
	HKEY key = 0;
	DWORD disposition = 0;
	int value;
	int ok = 0;

	RegCreateKeyExA(HKEY_CURRENT_USER, g_unk0x53e440, 0, 0, 0, KEY_ALL_ACCESS, 0, &key,
					&disposition);
	if (p_set) {
		if (*p_language >= 0 && *p_language < 9) {
			RegSetValueExA(key, g_unk0x53e468, 0, REG_DWORD, (BYTE*) p_language, 4);
			ok = 1;
		}
	}
	else if (disposition == REG_OPENED_EXISTING_KEY) {
		p_set = 4;
		if (RegQueryValueExA(key, g_unk0x53e468, 0, 0, (BYTE*) &value, (DWORD*) &p_set) == 0) {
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
	const char* name = g_unk0x53e4a8;
	if (!p_cd) {
		name = g_unk0x53e49c;
	}

	HKEY key = 0;
	DWORD disposition = 0;
	int ok;

	RegCreateKeyExA(HKEY_LOCAL_MACHINE, g_unk0x53e474, 0, 0, 0, KEY_ALL_ACCESS, 0, &key,
					&disposition);
	ok = 0;
	if (disposition == REG_OPENED_EXISTING_KEY) {
		DWORD size = 0x100;
		if (RegQueryValueExA(key, name, 0, 0, (BYTE*) g_unk0x5542f4, &size) == 0) {
			int length = strlen(g_unk0x5542f4);
			if (length > 0 && g_unk0x5542f4[length - 1] != '\\') {
				g_unk0x5542f4[length] = '\\';
				g_unk0x5542f4[length + 1] = 0;
			}

			*p_path = g_unk0x5542f4;
			ok = 1;
		}
	}

	RegCloseKey(key);
	return ok;
}

// FUNCTION: LEGORACERS2 0x40a6d0
int cGameManager::FUN_0040a6d0()
{
	char* base;
	int ok = 0;

	if (g_unk0x5543f8.GetLR2DirectoryPath(&base, 1)) {
		sFileName name;
		sprintf(name.m_name, "%slanguage\\export.Swe", base);
		cFileCat::GetFileCat()->FUN_004a2d80(1, 1);
		if (cFile::FileExists(name.m_name)) {
			if (FUN_004a4bc0(name.m_name) == 4) {
				ok = 1;
			}
		}

		cFileCat::GetFileCat()->FUN_004a2d80(1, 0);
	}

	return ok;
}

// FUNCTION: LEGORACERS2 0x40a760
void cGameManager::FUN_0040a760()
{
	sFileName path;
	FUN_0040a7d0(path.m_name, 1);
	strcat(path.m_name, "\\Photos");
	FUN_004bb1f0(&path);
}

// The original imports SHGetFolderPathA from SHFOLDER.dll (the shfolder.h redistributable). VC98's headers
// predate it, so it is declared here; the import library is built from cmake/shfolder/.
extern "C" __declspec(dllimport) HRESULT WINAPI SHGetFolderPathA(HWND, int, HANDLE, DWORD, LPSTR);

// Writes "<My Documents>\Games\LEGO Racers 2" to p_path, creating the two directories when p_create
// is set. 0x8005 is CSIDL_PERSONAL | CSIDL_FLAG_CREATE.
// FUNCTION: LEGORACERS2 0x40a7d0
void cGameManager::FUN_0040a7d0(char* p_path, int p_create)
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
