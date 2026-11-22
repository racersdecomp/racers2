#include "cheatinput.h"
#include "gamemgr.h"
#include "hud.h"
#include "frontend.h"

#include "attractmode.h"
#include "cinematicmanager.h"
#include "effectsmanager.h"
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
#include "unk5331f0.h" // (also stubs_g6.h: FUN_0045ba20)
inline void cGmObj0xb8::FUN_00494a50() { ((cNetworkControl*) this)->FUN_00494a50(); }


// Unit 0x406dd0 - 0x40a870. Compiler-generated static initialisers, in order: 0x406dd0/0x406de0
// (maths.h 2 pi, pi at 0x52f510), 0x406e00, 0x406e30, 0x406e60 (g_unk0x55e0f0), 0x406e80, 0x406eb0,
// 0x406ed0/0x406ee0 (the description of the manager), 0x406f40 (constructs the manager and
// registers its destructor) and 0x406f80/0x406f90.

// The per-player blocks of the game data are 0x344 bytes apart; their layout is not decoded yet.
static __forceinline int& GmPlayerInt(int p_index, int p_offset)
{
	return *(int*) ((char*) gpRaceData + p_index * 0x344 + p_offset);
}


// GLOBAL: LEGORACERS2 0x52f51c
const float g_unk0x52f51c = 0.8f;

// GLOBAL: LEGORACERS2 0x55e0e0
const float g_unk0x55e0e0 = g_unk0x52f51c * 3.0f - g_unk0x52f51c;

// GLOBAL: LEGORACERS2 0x52f520
const float g_unk0x52f520 = 0.25f;

// GLOBAL: LEGORACERS2 0x55dfd8
const float g_gmInvQ = 1.0f / g_unk0x52f520;

// GLOBAL: LEGORACERS2 0x55e0f0
sName24 g_unk0x55e0f0 = sName24("noname");

// GLOBAL: LEGORACERS2 0x53e3b8
float g_unk0x53e3b8 = 0.5f;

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

// GLOBAL: LEGORACERS2 0x55dfdc
float g_unk0x55dfdc = 1.0f / g_unk0x53e3b8;

// GLOBAL: LEGORACERS2 0x52f524
const float g_unk0x52f524 = 0.25f;

// GLOBAL: LEGORACERS2 0x55e0e4
const float g_unk0x55e0e4 = 1.0f / g_unk0x52f524;

// The manager's description is built in a stack temporary and then copied (13 dwords) into the
// global: a by-value helper returning a named local.
static inline sObjectDescHeader FUN_inline_ManagerDesc(unsigned int p_flags, const sName24& p_name, const sName24& p_parentName)
{
	sObjectDescHeader desc(p_flags, p_name, p_parentName);
	return desc;
}

// GLOBAL: LEGORACERS2 0x5542c0
sObjectDescHeader g_unk0x5542c0 = FUN_inline_ManagerDesc(2, sName24("Game Manager"), sName24(g_unk0x553888));

// GLOBAL: LEGORACERS2 0x5542f4
char g_unk0x5542f4[0x100];

// GLOBAL: LEGORACERS2 0x5543f8
cGameManager g_unk0x5543f8 = cGameManager(&g_unk0x5542c0);

// GLOBAL: LEGORACERS2 0x55dfe0
sFileName g_unk0x55dfe0 = sFileName("Game Data\\Text\\Lego Strings");

// FUNCTION: LEGORACERS2 0x406fa0
cGameManager::cGameManager(sObjectDescHeader* p_desc)
	: cObject(9, (sObjectDesc*) p_desc, 0), m_unk0x58(0), m_unk0x5c(0), m_unk0x60(-1), m_unk0x64(0), m_unk0x68(0), m_unk0x6c(0),
	  m_unk0x70(0), m_unk0x74(0), m_unk0x78(0), m_unk0x7c(0), m_unk0x80(0), m_unk0x84(0), m_unk0x88(0),
	  m_unk0x8c(0), m_unk0x90(0), m_unk0x94(0), m_unk0x98(0), m_unk0x9c(0), m_unk0xa0(0), m_unk0xa4(0),
	  m_unk0xac(0), m_unk0xb0(0), m_unk0xb4(0), m_unk0xb8(0), m_unk0xbc(0), m_unk0xc0(0), m_unk0xc4(0),
	  m_unk0xd0(0), m_unk0xd4(0), m_unk0xd8(0), m_unk0xdc(0), m_unk0xe0(-1)
{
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

// File-local helpers for FUN_004a2f10 (0x407250).

// The shared empty function 0x479030; the original calls it on some freshly built objects.
inline void FUN_inline_GmEmpty(void* p_this)
{
	((cSecondaryEffectsManager*) p_this)->cSecondaryEffectsManager::FUN_004aa790();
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
void cGameManager::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x64 = FUN_0042af30() == 0;
		if (m_unk0x64 == 0) {
			return;
		}

		FUN_0040a760();
		FUN_004b95e0();
		for (int i = 0; i < 8; i++) {
			gpControlInterface->FUN_004b8040(this, i, 1, 0);
			m_unk0xf0[i] = (cGmCar*) gpControlInterface->FUN_004b7f60(this, i, 0, 1);
		}

		FUN_0040a970();
		FUN_0040abc0();
		FUN_0040ac30();
		m_unk0x74 = new cLocalisationStringsManager;
		m_unk0x74->FUN_004b75c0(&g_unk0x55dfe0, g_unk0x53e3c4, 9);
		m_unk0x74->FUN_004b77b0(gpGameData->m_language, 0, 0x10);
		g_overlayManager.FUN_004b3880((int) m_unk0x74);
		FUN_0040a3d0();
		m_unk0xcc = (cGmObj0xcc*) new cLegoFontManager;
		FUN_inline_GmEmpty(m_unk0xcc);

		sObjectDescHeader pauseDesc(10, sName24("Pause Detector"), sName24(g_unk0x553888));
		m_unk0x6c = new cPauseDetector((sObjectDesc*) &pauseDesc);
		m_unk0x6c->m_flags |= 0x400000;
		m_unk0x6c->FUN_004a2f10();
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
		sGmBodyDesc bodyDesc(sObjectDescHeader(2, sName24("Bodypart Manager"), sName24(g_unk0x553888)), heads, torsos,
			legs, faces, alienHeads, alienTorsos, ramaHeads, ramaTorsos);
		m_unk0x9c = new cGmObj0x9c(&bodyDesc.m_head, (const sFileName*) bodyDesc.m_names);
		m_unk0x9c->m_flags |= 0x400000;
		m_unk0x9c->FUN_004a2f10();

		m_unk0x90 = (sUnk0x554488*) new cOverlayTextureManager;
		m_unk0x8c = new cStoryManager;
		FUN_inline_GmEmpty(m_unk0x8c);

		sGmHeadDesc secondaryDesc(sObjectDescHeader(2, sName24("Secondary Manager"), sName24(g_unk0x553888)));
		m_unk0x78 = new cHudResources((sObjectDesc*) &secondaryDesc);
		m_unk0x78->m_flags |= 0x400000;
		m_unk0x78->FUN_004a2f10();

		sObjectDescHeader killDesc(2, sName24("KillSphereSupervisor"), sName24(g_unk0x553888));
		m_unk0xc0 = new cKillSphereSupervisor((sObjectDesc*) &killDesc);
		m_unk0xc0->m_flags |= 0x400000;
		m_unk0xc0->FUN_004a2f10();

		sObjectDescHeader reverbDesc(10, sName24("ReverbManager"), sName24(g_unk0x553888));
		m_unk0xc4 = new cReverbAreaManager((sObjectDesc*) &reverbDesc);
		m_unk0xc4->m_flags |= 0x400000;
		m_unk0xc4->FUN_004a2f10();

		sGmHeadDesc battleDesc(sObjectDescHeader(2, sName24("Battle Manager"), sName24(g_unk0x553888)));
		m_unk0x80 = new cBattleManager(&battleDesc.m_head);
		m_unk0x80->m_flags |= 0x400000;
		m_unk0x80->FUN_004a2f10();

		sGmHeadDesc foyerDesc(sObjectDescHeader(2, sName24("Foyer Manager"), sName24(g_unk0x553888)));
		m_unk0x84 = new cFoyerManager((sObjectDesc*) &foyerDesc);
		m_unk0x84->m_flags |= 0x400000;
		m_unk0x84->FUN_004a2f10();

		sGmHeadDesc textBoxDesc(sObjectDescHeader(2, sName24("Text Box Manager"), sName24(g_unk0x553888)));
		m_unk0x94 = new cUnk0x55448c((sObjectDesc*) &textBoxDesc);
		m_unk0x94->m_flags |= 0x400000;
		m_unk0x94->FUN_004a2f10();

		sGmHeadDesc npcDesc(sObjectDescHeader(2, sName24("NPC Text Manager"), sName24(g_unk0x553888)));
		m_unk0x98 = new cNPCTextManager((sObjectDesc*) &npcDesc);
		m_unk0x98->m_flags |= 0x400000;
		m_unk0x98->FUN_004a2f10();

		sGmHeadDesc fxDesc(sObjectDescHeader(2, sName24("SecondaryFX Manager"), sName24(g_unk0x553888)));
		m_unk0xa8 = new cSecondaryEffectsManager((sObjectDesc*) &fxDesc);
		m_unk0xa8->m_flags |= 0x400000;
		m_unk0xa8->FUN_004a2f10();

		sGmHeadDesc menuDesc(sObjectDescHeader(10, sName24("Menu Manager"), sName24(g_unk0x553888)));
		m_unk0xb0 = new cMenuManager((sObjectDesc*) &menuDesc);
		m_unk0xb0->m_flags |= 0x400000;
		m_unk0xb0->FUN_004a2f10();

		m_unk0xb4 = new cGmObj0xb4;
		m_unk0xb4->VTable0x00();

		sGmHeadDesc networkDesc(sObjectDescHeader(2, sName24("Network App Layer"), sName24(g_unk0x553888)));
		m_unk0xb8 = (cGmObj0xb8*) new cNetworkControl((sObjectDesc*) &networkDesc);
		m_unk0xb8->m_flags |= 0x400000;
		m_unk0xb8->FUN_004a2f10();

		m_unk0xc8 = new cDemoManager;
		m_unk0xc8->m_flags |= 0x400000;
		m_unk0xc8->FUN_004a2f10();

		// One record per player, copied out of the game data (0x344 bytes apart from 0x4c).
		sGmPlayerRec** slot = m_unk0x110;
		for (int offset = 0; offset < 0x1a20; offset += 0x344) {
			*slot = new sGmPlayerRec(sObjectDescHeader(2, sName24("EMPTY"), sName24(g_unk0x553888)),
				(const int*) ((char*) gpRaceData + offset + 0x4c));
			slot++;
		}

		m_unk0xd4 = new cLoadingScreensManager;
		FUN_inline_GmEmpty(m_unk0xd4);

		sGmHeadDesc printerDesc(sObjectDescHeader(2, sName24("ScreenPrinter"), sName24(g_unk0x553888)));
		m_unk0x9bdc = new cScreenPrint((sObjectDesc*) &printerDesc);
		m_unk0x9bdc->m_flags |= 0x400000;
		m_unk0x9bdc->FUN_004a2f10();

		if (FUN_004b4a60("/overdraw")) {
			FUN_0049a760()->m_unk0x10 = 1;
		}

		FUN_0045f610();
		m_unk0xd8 = new sGmTextList;
	}

	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x407f00
cUnk0x52f63c::cUnk0x52f63c(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0)
{
}

// FUNCTION: LEGORACERS2 0x407f30
int cBodypartManager::VTable0x50()
{
	return 0x49c;
}

// FUNCTION: LEGORACERS2 0x407f40
void cGameManager::FUN_004a2fe0()
{
	sGmTextList* list = m_unk0xd8;
	if (list) {
		list->m_count = 0;
		list->m_active = 0;
		delete list;
	}

	FUN_0045f6c0();
	if (m_unk0x9bdc) {
		m_unk0x9bdc->FUN_004a2fe0();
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
		m_unk0xc8->FUN_004a2fe0();
		delete m_unk0xc8;
		m_unk0xc8 = 0;
	}

	if (m_unk0xb8) {
		m_unk0xb8->FUN_004a2fe0();
		delete m_unk0xb8;
		m_unk0xb8 = 0;
	}

	if (m_unk0xb4) {
		m_unk0xb4->VTable0x04();
		delete m_unk0xb4;
		m_unk0xb4 = 0;
	}

	if (m_unk0xb0) {
		m_unk0xb0->FUN_004a2fe0();
		delete m_unk0xb0;
		m_unk0xb0 = 0;
	}

	if (m_unk0xa8) {
		m_unk0xa8->FUN_004a2fe0();
		delete m_unk0xa8;
		m_unk0xa8 = 0;
	}

	if (m_unk0x98) {
		m_unk0x98->FUN_004a2fe0();
		delete m_unk0x98;
		m_unk0x98 = 0;
	}

	if (m_unk0x94) {
		m_unk0x94->FUN_004a2fe0();
		delete m_unk0x94;
		m_unk0x94 = 0;
	}

	if (m_unk0x84) {
		m_unk0x84->FUN_004a2fe0();
		delete m_unk0x84;
		m_unk0x84 = 0;
	}

	if (m_unk0x80) {
		m_unk0x80->FUN_004a2fe0();
		delete m_unk0x80;
		m_unk0x80 = 0;
	}

	if (m_unk0xc4) {
		m_unk0xc4->FUN_004a2fe0();
		delete m_unk0xc4;
		m_unk0xc4 = 0;
	}

	if (m_unk0xc0) {
		m_unk0xc0->FUN_004a2fe0();
		delete m_unk0xc0;
		m_unk0xc0 = 0;
	}

	if (m_unk0x78) {
		m_unk0x78->FUN_004a2fe0();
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
		m_unk0x9c->FUN_004a2fe0();
		delete m_unk0x9c;
		m_unk0x9c = 0;
	}

	if (m_unk0x70) {
		delete m_unk0x70;
		m_unk0x70 = 0;
	}

	if (m_unk0x6c) {
		m_unk0x6c->FUN_004a2fe0();
		delete m_unk0x6c;
		m_unk0x6c = 0;
	}

	if (m_unk0xcc) {
		m_unk0xcc->FUN_0042ce80();
		FUN_inline_GmDelete(m_unk0xcc);
	}

	if (m_unk0x74) {
		g_overlayManager.FUN_004b3890((int) m_unk0x74);
		m_unk0x74->FUN_004b7740();
		FUN_inline_GmDelete(m_unk0x74);
		m_unk0x74 = 0;
	}

	cObject::FUN_004a2fe0();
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
			m_unk0xa8->m_unk0x58->FUN_00478dd0(0, 0);
			m_unk0x78->FUN_004279b0();
			m_unk0x5c = 1;
		}

		break;
	case 1: {
		if (m_unk0x78->m_unk0x64) {
			if (!m_unk0x78->FUN_0042ac90(1)) {
				break;
			}

			m_unk0x78->FUN_0042a380(1);
		}

		m_unk0x78->FUN_00428650();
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
		FUN_00408710();
		unsigned int option = (m_unk0x78->m_unk0x17c->m_active >> 11) & 1;
		((cGmRenderer*) gpRenderer)->VTable0x17c(option);
		gpControlInterface->m_unk0x68 = option;
		break;
	}
	case 2: {
		if (!m_unk0x78->FUN_0042ac90(1)) {
			break;
		}

		FUN_00408850();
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
			FUN_004095e0();
			FUN_inline_GetFrameTimer()->FUN_004a3810(0);
			g_unk0x5543f8.FUN_004095b0();
			m_unk0x84->FUN_0043a3d0();
			m_unk0x5c = 1;
		}

		break;
	case 4: {
		sGmTextList* list = m_unk0xd8;
		if (list && list->m_active) {
			cTextString** it = list->m_items;
			for (int i = 0; i < list->m_count; it++, i++) {
				// original: the text is moved before its pointer is tested for null
				sVec2 delta(0.0f, list->m_unk0x2e8);
				(*it)->FUN_004b3dc0(&delta);
				cTextString* item = *it;
				int visible;
				if (item) {
					float top = item->m_desc.m_y;
					if (item->FUN_004b3ec0() + item->m_desc.m_y > list->m_unk0x2d8.m_y && top < list->m_unk0x2e0.m_y) {
						visible = 1;
					}
					else {
						visible = 0;
					}
				}
				else {
					visible = 0;
				}

				item->FUN_004b3950(visible);
			}

			float bottom;
			cTextString** last = &list->m_items[list->m_count - 1];
			if (!*last) {
				bottom = -1.0f;
			}
			else {
				bottom = (*last)->FUN_004b3ec0() + (*last)->m_desc.m_y;
			}

			if (bottom < list->m_unk0x2d8.m_y) {
				list->FUN_004086a0();
			}
		}

		if (m_unk0x5c == 0) {
			FUN_00409950();
			if (m_unk0xb8->m_unk0x5c == 3) {
				m_unk0x7c->m_state = 0;
			}

			m_unk0x5c = 1;
		}

		break;
	}
	case 5:
		if (m_unk0x5c == 0) {
			FUN_00409950();
			FUN_inline_GetFrameTimer()->FUN_004a3810(0);
			if (m_unk0xb8->m_unk0x5c == 3) {
				m_unk0x80->m_state = 0;
			}

			m_unk0x5c = 1;
		}

		break;
	case 6:
		if (m_unk0x5c == 0) {
			FUN_00409950();
			FUN_inline_GetFrameTimer()->FUN_004a3810(0);
			m_unk0xbc->VTable0x54(g_gmData->m_unk0x10 - 1);
			m_unk0x5c = 1;
		}

		break;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4086a0
void sGmTextList::FUN_004086a0()
{
	if (m_active) {
		cTextString** item = m_items;
		for (int i = 0; i < m_count; item++, i++) {
			(*item)->FUN_004b3920();
		}

		m_active = 0;
		m_count = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4086e0
void cGameManager::FUN_004086e0()
{
	cObjectList::FUN_004a2dd0()->FUN_004a35f0();
	FUN_004091a0();
	cRandom* random = FUN_004b99b0();
	random->m_float0.m_seed = random->m_unk0x40;
	random->m_int0.m_seed = random->m_unk0x44;
	random->m_unk0x48 = 1;
}

// FUNCTION: LEGORACERS2 0x408710
void cGameManager::FUN_00408710()
{
	((cGmRenderer*) gpRenderer)->VTable0x188(gpGameData->m_unk0x218);
	((cGmRenderer*) gpRenderer)->VTable0x08(0);
	cLoadingScreensManager* progress = g_unk0x5544cc;
	progress->FUN_004338f0(0);
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		FUN_0042a860();
	}

	progress->FUN_004339e0(1);
	((cGmRenderer*) gpRenderer)->VTable0x08(1);
	FUN_0040a170(0);
	progress->FUN_00502a10(0.05f);
	progress->FUN_004339e0(0);
	FUN_004092d0();
	progress->FUN_00502a10(0.06f);
	progress->FUN_004339e0(0);
	FUN_00408bf0(0.06f, 0.2f);
	cCinematicDirector::FUN_0045ba20();
	FUN_0047e360();
	progress->FUN_00502a10(0.21f);
	progress->FUN_004339e0(0);
	m_unk0xdc = new cLegoWorld(FUN_00408910(g_gmData->m_unk0x0c));
	m_unk0xdc->FUN_004a2f10();
	progress->FUN_00502a10(0.22f);
	progress->FUN_004339e0(0);
	m_unk0xe0 = g_gmData->m_unk0x0c;
}

// FUNCTION: LEGORACERS2 0x408850
void cGameManager::FUN_00408850()
{
	m_unk0x94->FUN_00439030();
	if (m_unk0xdc) {
		m_unk0xdc->FUN_004a2fe0();
		delete m_unk0xdc;
		m_unk0xdc = 0;
	}

	FUN_0047e3b0();
	cCinematicDirector::FUN_0045ba70();
	FUN_004091e0();
	FUN_00409550();
	FUN_0040a1d0(0);
	m_unk0xe0 = -1;
	gpInputSystem->VTable0x00(0);
	sControllerState state;
	gpControlInterface->FUN_004b8250(this, &state, 0, 1);
	FUN_004af2f0(1)->VTable0x1c(-1);
	FUN_004af2f0(1)->VTable0x50(0);
}

// FUNCTION: LEGORACERS2 0x408910
char* cGameManager::FUN_00408910(int p_level)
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
	// ?$S34@?8??FUN_00408910@cGameManager@@QAEPADH@Z@4EA

	// static local at 0x55e060 (not a reccmp GLOBAL: D8)
	// ?s_path@?8??FUN_00408910@cGameManager@@QAEPADH@Z@4UsFileName@@A
	static sFileName s_path;
	sprintf(s_path.m_name, "Game Data\\Saved Worlds\\%s.wrl", name);
	return s_path.m_name;
}

// The "NoName" object at 0xa0 of the manager is the unique brick list (cLegoUniqueBlocks, vtable 0x52f68c,
// uniquebricks.h); its constructor is inline here (0x408ec2). It was a placeholder class with the
// cObject vtable, so its FUN_004a2f10 never loaded the list (the standalone race crashed building the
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
void cGameManager::FUN_00408bf0(float p_a, float p_b)
{
	float span = p_b - p_a;

	sGmHeadDesc effectsDesc(sObjectDescHeader(2, sName24("Effects Manager"), sName24(g_unk0x553888)));
	m_unk0xa4 = new cEffectsManager((sObjectDesc*) &effectsDesc);
	m_unk0xa4->m_flags |= 0x400000;
	m_unk0xa4->FUN_004a2f10();
	m_unk0xd4->FUN_00502a10(span * 0.1f + p_a);
	m_unk0xd4->FUN_004339e0(0);

	sGmHeadDesc weaponsDesc(sObjectDescHeader(2, sName24("Weapons Manager"), sName24(g_unk0x553888)));
	m_unk0xac = new cWeaponsManager((sObjectDesc*) &weaponsDesc);
	m_unk0xac->m_flags |= 0x400000;
	m_unk0xac->FUN_004a2f10();
	float second = span * 0.2f + p_a;
	m_unk0xd4->FUN_00502a10(second);
	m_unk0xd4->FUN_004339e0(0);

	// original: the address of this STACK array is stored in the object (m_unk0x1e0); nothing in the
	// unique-bricks unit reads +0x1e0 back, so the dangling pointer is never used.
	int* players[8];
	for (int i = 0; i < 8; i++) {
		players[i] = (int*) ((char*) gpRaceData + 0x6c + i * 0x344);
	}

	sObjectDescHeader noNameDesc(2, sName24("NoName"), sName24(g_unk0x553888));
	sGmBricksDesc bricks(noNameDesc, (void**) players, g_gmData->m_unk0x18, second, span * 0.7f + p_a,
		UniqueBrickNamesFile, sFileName(g_unk0x553888), sFileName(g_unk0x553888));
	m_unk0xa0 = new cLegoUniqueBlocks((sObjectDesc*) &bricks, (sUniqueBricksInit*) bricks.m_name0x60);
	m_unk0xa0->FUN_004a2f10();
	m_unk0x98->FUN_00460190(g_gmData->m_unk0x0c);
	m_unk0xd4->FUN_00502a10(span * 0.75f + p_a);
	m_unk0xd4->FUN_004339e0(0);

	sUnk0x554488* list = g_unk0x554488;
	for (int j = 0; j < g_gmData->m_unk0x18; j++) {
		if (GmPlayerInt(j, 0x58) == 1) {
			list->FUN_00435b40((char*) gpRaceData + j * 0x344 + 0x370);
		}
	}

	m_unk0xd4->FUN_00502a10(span * 0.8f + p_a);
	m_unk0xd4->FUN_004339e0(0);
	m_unk0xbc = (cGmObj0xbc*) FUN_00496760(g_gmData->m_unk0x0c);
	m_unk0xd4->FUN_00502a10(span * 0.9f + p_a);
	m_unk0xd4->FUN_004339e0(0);

	sObjectDescHeader collDesc(2, sName24("CollSFX Manager"), sName24(g_unk0x553888));
	m_unk0xd0 = new cCollisionSFXManager((sObjectDesc*) &collDesc);
	m_unk0xd0->FUN_004a2f10();
	m_unk0xd4->FUN_00502a10(span + p_a);
	m_unk0xd4->FUN_004339e0(0);
}

// 0x409190 is the shared empty constructor, annotated as sVec2::sVec2 (stubs.cpp).
sGmUnk0x24::sGmUnk0x24()
{
}

// FUNCTION: LEGORACERS2 0x4091a0
void cGameManager::FUN_004091a0()
{
	if (m_unk0xac) {
		m_unk0xac->FUN_004a2f10();
	}

	if (m_unk0xa4) {
		m_unk0xa4->FUN_004a2f10();
	}

	m_unk0xa4->m_unk0x88->FUN_00476040();
}

// FUNCTION: LEGORACERS2 0x4091e0
void cGameManager::FUN_004091e0()
{
	if (m_unk0xd0) {
		m_unk0xd0->FUN_004a2fe0();
		delete m_unk0xd0;
		m_unk0xd0 = 0;
	}

	if (m_unk0xbc) {
		m_unk0xbc->FUN_004a2fe0();
		delete m_unk0xbc;
		m_unk0xbc = 0;
	}

	g_unk0x554488->FUN_00435bc0(&g_gmData->m_unk0x370);
	m_unk0x98->FUN_004603e0(m_unk0xe0);

	if (m_unk0xa0) {
		m_unk0xa0->FUN_004a2fe0();
		delete m_unk0xa0;
		m_unk0xa0 = 0;
	}

	if (m_unk0xac) {
		m_unk0xac->FUN_004a2fe0();
		delete m_unk0xac;
		m_unk0xac = 0;
	}

	if (m_unk0xa4) {
		m_unk0xa4->FUN_004a2fe0();
		delete m_unk0xa4;
		m_unk0xa4 = 0;
	}
}

// The camera description built in one expression: the rotation and position temporaries are alive
// together (separate slots in the original) and the bits go through setters (separate and / or).
struct sGmCameraDescC : public sGmCameraDesc {
	sGmCameraDescC(const sObjectDescHeader& p_head, const sViewport& p_view, const sQuat& p_rot, const sVec3& p_pos)
	{
		*(sObjectDescHeader*) m_head = p_head;
		m_rot = p_rot;
		m_viewport[0] = p_view.m_x;
		m_viewport[1] = p_view.m_y;
		m_viewport[2] = p_view.m_width;
		m_viewport[3] = p_view.m_height;
		m_pos = p_pos;
	}

	void SetCamera(int p_v) { m_bits.m_camera = p_v; }
	void SetB3(int p_v) { m_bits.m_b3 = p_v; }
	void SetB4(int p_v) { m_bits.m_b4 = p_v; }
	void SetB56(int p_v) { m_bits.m_b56 = p_v; }
	void SetB7(int p_v) { m_bits.m_b7 = p_v; }
};

// FUNCTION: LEGORACERS2 0x408a10
void cGameManager::FUN_00408a10(int p_index, const sViewport& p_viewport, int p_a, int p_flag)
{
	sObjectDescHeader head(0, sName24("NoName"), sName24(g_unk0x553888));
	sGmCameraDescC desc(head, p_viewport, sQuatC(0.0f, 0.0f, 0.0f, 1.0f), sVec3C(0.0f, 0.0f, 0.0f));
	desc.SetCamera(p_index);
	desc.SetB3(0);
	desc.SetB4(0);
	desc.SetB56(0);
	desc.SetB7(1);
	desc.m_unk0x64 = 0.01f;

	cCamera* camera = new cCamera((sCameraDesc*) &desc);
	m_unk0xe4[p_index] = camera;
	camera->FUN_004a2f10();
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

// FUNCTION: LEGORACERS2 0x4092d0
void cGameManager::FUN_004092d0()
{
	switch (g_gmData->m_unk0x1c) {
	case 0: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		FUN_00408a10(0, sViewport(0, 0, fullWidth, fullHeight), 0, 1);
		break;
	}
	case 1: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		FUN_00408a10(0, sViewport(0, 0, width, half), 1, 1);
		FUN_00408a10(1, sViewport(0, half, width, half), 2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		FUN_00408a10(2, sViewport(0, 0, fullWidth, fullHeight), 0, 0);
		break;
	}
	case 2: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		FUN_00408a10(0, sViewport(0, 0, half, height), 1, 1);
		FUN_00408a10(1, sViewport(half, 0, half, height), 2, 1);
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		FUN_00408a10(2, sViewport(0, 0, fullWidth, fullHeight), 0, 0);
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409440
void cGameManager::FUN_00409440()
{
	switch (g_gmData->m_unk0x1c) {
	case 0: {
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[0]->FUN_004ba810(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	case 1: {
		int width = gpDisplayChars->m_width;
		int half = (unsigned int) gpDisplayChars->m_height >> 1;
		m_unk0xe4[0]->FUN_004ba810(sViewport(0, 0, width, half));
		m_unk0xe4[1]->FUN_004ba810(sViewport(0, half, width, half));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[2]->FUN_004ba810(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	case 2: {
		int half = (unsigned int) gpDisplayChars->m_width >> 1;
		int height = gpDisplayChars->m_height;
		m_unk0xe4[0]->FUN_004ba810(sViewport(0, 0, half, height));
		m_unk0xe4[1]->FUN_004ba810(sViewport(half, 0, half, height));
		int fullHeight = gpDisplayChars->m_height;
		int fullWidth = gpDisplayChars->m_width;
		m_unk0xe4[2]->FUN_004ba810(sViewport(0, 0, fullWidth, fullHeight));
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x409550
void cGameManager::FUN_00409550()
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

			camera->FUN_004a2fe0();
			delete camera;
			*slot = 0;
		}

		slot--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4095b0
void cGameManager::FUN_004095b0()
{
	cCamera** slot = m_unk0xe4;
	for (int i = 0; i < 3; i++, slot++) {
		if (*slot) {
			(*slot)->FUN_004ba3b0();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4095e0
void cGameManager::FUN_004095e0()
{
	if (m_unk0x84->m_unk0xe8) {
		m_unk0xdc->FUN_0049b190(sName24("Explore"), 1);
	}
	else {
		m_unk0xdc->FUN_0049b190(sName24("Foyer"), 1);
	}
	m_unk0xd4->FUN_00502a10(0.25f);
	m_unk0xd4->FUN_004339e0(0);
	m_unk0xdc->FUN_0049b340(0.25f, 0.8f);

	sGmHudDesc hudDesc(sObjectDescHeader(2, sName24("HUD Manager"), sName24(g_unk0x553888)), 2);
	m_unk0x88 = new cHUDManager((sObjectDesc*) &hudDesc);
	m_unk0x88->FUN_004a2f10();
	unsigned int* hudFlags = &m_unk0x88->m_flags;
	*hudFlags |= 0x400000;
	m_unk0xd4->FUN_00502a10(0.9f);
	m_unk0xd4->FUN_004339e0(0);
	GmPlayerInt(0, 0x5c) = 0;
	g_gmData->m_unk0x28[0] = (cGmPlayer*) FUN_004487b0(0);
	m_unk0x84->m_unk0x64 = (cFoyerTarget*) g_gmData->m_unk0x28[0];
	m_unk0xd4->FUN_00502a10(0.95f);
	m_unk0xd4->FUN_004339e0(0);
	FUN_0040a250(1);
	m_unk0xd4->FUN_00502a10(0.97f);
	m_unk0xd4->FUN_004339e0(0);
	if (!m_unk0x84->m_unk0xe8) {
		m_unk0x84->FUN_0043ad60(m_unk0xe0);
	}

	cGmObj0x47e360* mode = (cGmObj0x47e360*) FUN_0047e360();
	mode->m_unk0x58 = 1;
	mode->m_unk0x5c = g_gmData->m_unk0x28[0];
	m_unk0xd4->FUN_00502a10(0.99f);
	m_unk0xd4->FUN_004339e0(0);
	cUnk0x475a50* effects = m_unk0xa4->m_unk0x80;
	effects->FUN_00475b80((int) m_unk0x8c->FUN_00411760());
	m_unk0xd4->FUN_00502a10(1.0f);
	m_unk0xd4->FUN_004339e0(0);
	g_unk0x5544cc->FUN_004339a0();
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		FUN_0042a860();
	}

	FUN_00409440();
	gpGameData->m_unk0x218 = ((cGmRenderer*) gpRenderer)->VTable0x184();
	FUN_004af2f0(1)->VTable0x38();
	cMemorySystem::GetInstance()->FUN_004a4530();
}

// The Race Manager's description: the header copied in by value (the original builds the header
// in a temporary and copies it).
struct sGmRaceDesc {
	sGmRaceDesc(const sObjectDescHeader& p_head) : m_head(p_head) {}

	sObjectDescHeader m_head; // 0x00
};

// FUNCTION: LEGORACERS2 0x409950
void cGameManager::FUN_00409950()
{
	cRandom* random = FUN_004b99b0();
	random->m_unk0x40 = random->m_float0.m_seed;
	random->m_unk0x44 = random->m_int0.m_seed;
	random->m_unk0x48 = 0;

	if (m_unk0x58 == 4) {
		sGmRaceDesc raceDesc(sObjectDescHeader(2, sName24("Race Manager"), sName24(g_unk0x553888)));
		m_unk0x7c = new cGmObj0x7c(&raceDesc.m_head);
		m_unk0x7c->m_flags |= 0x400000;
		m_unk0x7c->FUN_004a2f10();
	}

	m_unk0xd4->FUN_00502a10(0.23f);
	m_unk0xd4->FUN_004339e0(0);
	m_unk0xdc->FUN_0049b190(sName24("Static"), 1);
	m_unk0xd4->FUN_00502a10(0.24f);
	m_unk0xd4->FUN_004339e0(0);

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

	m_unk0xdc->FUN_0049b190(sName24(name), 0);
	m_unk0xd4->FUN_00502a10(0.25f);
	m_unk0xd4->FUN_004339e0(0);
	m_unk0xdc->FUN_0049b340(0.25f, 0.85f);

	sGmHudDesc hudDesc(sObjectDescHeader(2, sName24("HUD Manager"), sName24(g_unk0x553888)), 0);
	if (m_unk0x58 == 6) {
		hudDesc.m_mode = 1;
	}
	m_unk0x88 = new cHUDManager((sObjectDesc*) &hudDesc);
	m_unk0x88->FUN_004a2f10();
	unsigned int* hudFlags = &m_unk0x88->m_flags;
	*hudFlags |= 0x400000;
	m_unk0xd4->FUN_00502a10(0.9f);
	m_unk0xd4->FUN_004339e0(0);

	if (m_unk0x58 != 5) {
		sName24 aiName("AI Supervisor Bonus");
		if (m_unk0x58 == 4) {
			sprintf(aiName.m_name, "AI Supervisor Track %d", g_gmData->m_unk0x10);
		}

		cObject* supervisor = FUN_004a37f0(&aiName, 1, 0);
		if (m_unk0x7c) {
			m_unk0x7c->m_unk0x68 = (cAIManager*) supervisor;
		}
	}

	if (m_unk0x58 == 4) {
		sName24 cpName;
		sprintf(cpName.m_name, "CP Supervisor Track %d", g_gmData->m_unk0x10);
		cGmCpSupervisor* cp = (cGmCpSupervisor*) FUN_004a37f0(&cpName, 1, 0);
		m_unk0x7c->m_unk0x64 = (cCheckPointSupervisor*) cp;
		int type = g_gmData->m_unk0x08;
		cp->m_unk0x60 = g_gmData->m_unk0x14;
		cp->m_unk0x64 = (type == 5);
		if (g_gmData->m_unk0x08 == 6) {
			g_unk0x554484->FUN_00411110();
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
	m_unk0xd4->FUN_004339e0(0);
	FUN_0040a250(1);
	m_unk0xd4->FUN_00502a10(0.98f);
	m_unk0xd4->FUN_004339e0(0);
	cGmObj0x47e360* mode = (cGmObj0x47e360*) FUN_0047e360();
	if (g_gmData->m_unk0x04 != 0) {
		mode->m_unk0x58 = 1;
		mode->m_unk0x5c = g_gmData->m_unk0x28[0];
	}
	else {
		mode->m_unk0x58 = 0;
	}

	cUnk0x475a50* effects = m_unk0xa4->m_unk0x80;
	effects->FUN_00475b80((int) m_unk0x8c->FUN_00411760());
	if (m_unk0xb8->m_unk0x5c != 3) {
		m_unk0xb8->FUN_00494a50();
	}

	m_unk0xd4->FUN_00502a10(1.0f);
	m_unk0xd4->FUN_004339e0(0);
	g_unk0x5544cc->FUN_004339a0();
	if (!((cGmRenderer*) gpRenderer)->VTable0x08(2)) {
		FUN_0042a860();
	}

	FUN_00409440();
	gpGameData->m_unk0x218 = ((cGmRenderer*) gpRenderer)->VTable0x184();
	if (m_unk0x58 == 4) {
		m_unk0x7c->FUN_0040eb40();
	}

	FUN_004af2f0(1)->VTable0x38();
	cMemorySystem::GetInstance()->FUN_004a4530();
}

// FUNCTION: LEGORACERS2 0x409880
void cGameManager::FUN_00409880()
{
	if (!m_unk0x84->m_unk0xe4) {
		m_unk0x84->FUN_0043ae20(m_unk0xe0);
	}

	FUN_0040a250(0);
	g_gmData->m_unk0x28[0]->FUN_004a2fe0();
	delete g_gmData->m_unk0x28[0];
	g_gmData->m_unk0x28[0] = 0;
	m_unk0x88->FUN_004a2fe0();
	delete m_unk0x88;
	m_unk0x88 = 0;
	m_unk0xdc->FUN_0049b4d0();
	if (m_unk0x84->m_unk0xe4) {
		m_unk0xdc->FUN_0049b2e0(sName24("Explore"));
	}
	else {
		m_unk0xdc->FUN_0049b2e0(sName24("Foyer"));
	}
}

// FUNCTION: LEGORACERS2 0x409e50
void cGameManager::FUN_00409e50()
{
	char name[0x14];

	if (m_unk0x7c) {
		m_unk0x7c->FUN_0040eb50();
	}

	FUN_0040a250(0);
	for (int i = g_gmData->m_unk0x18 - 1; i >= 0; i--) {
		if (g_gmData->m_unk0x28[i]) {
			g_gmData->m_unk0x28[i]->FUN_004a2fe0();
			if (g_gmData->m_unk0x28[i]->m_unk0x11c) {
				operator delete(g_gmData->m_unk0x28[i]->m_unk0x11c);
			}

			delete g_gmData->m_unk0x28[i];
			g_gmData->m_unk0x28[i] = 0;
		}
	}

	FUN_004af2f0(1)->VTable0x1c(-1);
	m_unk0x88->FUN_004a2fe0();
	delete m_unk0x88;
	m_unk0x88 = 0;
	m_unk0xdc->FUN_0049b4d0();

	if (m_unk0x58 == 4) {
		sprintf(name, "Track %d", g_gmData->m_unk0x10);
	}
	else if (m_unk0x58 == 5) {
		sprintf(name, "Battle");
	}
	else {
		sprintf(name, "Bonus");
	}

	m_unk0xdc->FUN_0049b2e0(sName24(name));
	m_unk0xdc->FUN_0049b2e0(sName24("Static"));
	if (m_unk0x7c) {
		m_unk0x7c->FUN_004a2fe0();
		delete m_unk0x7c;
		m_unk0x7c = 0;
	}
}

// FUNCTION: LEGORACERS2 0x409fc0
void cGameManager::FUN_00409fc0(cGmPlayerObj* p_obj)
{
	if (p_obj->m_unk0x58 < 8) {
		gpControlInterface->FUN_004b8010(this, p_obj, p_obj->m_unk0x58, 0);
	}
}

// FUNCTION: LEGORACERS2 0x409fe0
void cGameManager::FUN_00409fe0(cGmPlayerObj* p_obj)
{
	if (p_obj->m_unk0x58 < 8) {
		gpControlInterface->FUN_004b8010(p_obj, this, 0, p_obj->m_unk0x58);
	}
}

// FUNCTION: LEGORACERS2 0x40a150
void cGameManager::FUN_0040a150(cGmPlayerObj* p_obj, int p_value)
{
	if (p_obj->m_unk0x58 < 8) {
		m_unk0xf0[p_obj->m_unk0x58]->m_unk0x170 = p_value;
	}
}

// FUNCTION: LEGORACERS2 0x40a170
void cGameManager::FUN_0040a170(int p_a)
{
	m_unk0xcc->FUN_0042cef0(p_a != 0);
	FUN_0040a230();
	m_unk0xb4->FUN_00433680();
	m_unk0x78->FUN_004276e0(p_a);
	g_unk0x554488->FUN_00434bc0();
	m_unk0xb0->FUN_0041c500(p_a == 0);
}

// FUNCTION: LEGORACERS2 0x40a1d0
void cGameManager::FUN_0040a1d0(int p_a)
{
	m_unk0xb0->FUN_0041c680(p_a == 0);
	g_unk0x554488->FUN_00434e30();
	m_unk0x78->FUN_004278d0();
	m_unk0xb4->FUN_00433700();
	m_unk0xcc->FUN_0042d020(p_a != 0);
}

// FUNCTION: LEGORACERS2 0x40a230
void cGameManager::FUN_0040a230()
{
	m_unk0xb0->FUN_0041c6d0();
	m_unk0x9bdc->FUN_0045f8d0();
}

// FUNCTION: LEGORACERS2 0x40a250
void cGameManager::FUN_0040a250(int p_a)
{
	int id = g_gmData->m_unk0x374;
	if (id >= 0) {
		for (int i = 0; i < 8; i++) {
			m_unk0x9c->FUN_0044e190(id, i, p_a);
		}
	}
}

// FUNCTION: LEGORACERS2 0x40a000
void cGameManager::FUN_0040a000(sControllerConfig* p_config, int p_mode, int p_index)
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

// FUNCTION: LEGORACERS2 0x40a290
void cGameManager::FUN_0040a290(int p_a, int p_b)
{
	if (!FUN_004b4a60("/nomusic")) {
		cPS2SoundInterface* sound = FUN_004af2f0(1);
		sFileName path;
		char* base = g_unk0x553888;
		FUN_0040a600(&base, 0);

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
void cGameManager::FUN_0040a3b0()
{
	FUN_004af2f0(1)->VTable0x60();
}

// FUNCTION: LEGORACERS2 0x40a3d0
void cGameManager::FUN_0040a3d0()
{
	wchar_t* text;
	sPlayerName name;

	m_unk0x74->FUN_004b78c0(0x391, &text);
	m_unk0x130.FUN_0040ad30(name.FUN_0040af30(text), 0);
	m_unk0x74->FUN_004b78c0(0x392, &text);
	m_unk0x130.FUN_0040ad30(name.FUN_0040af30(text), 1);
}

// FUNCTION: LEGORACERS2 0x40a440
void cGameManager::FUN_0040a440()
{
	m_unk0x68 = 1;

	const char* paths[3];
	paths[0] = "Game Data\\Movies\\LEGO splash.mpg";
	paths[1] = "Game Data\\Movies\\ATD splash.mpg";
	paths[2] = "Game Data\\Movies\\LR2 splash.mpg";
	char* base = g_unk0x553888;
	FUN_0040a600(&base, 0);

	cPS2SoundInterface* sound = FUN_004af2f0(1);
	if (!sound->VTable0x08()) {
		sound->VTable0x04();
	}

	cGmMoviePlayer* player = FUN_0049a390();
	sFileName path;
	int i;
	const char** name;
	for (i = 0, name = paths; i < 3; i++, name++) {
		sprintf(path.m_name, "%s%s", base, *name);
		player->VTable0x00(path.m_name, i != 0);
	}

	FUN_inline_GetFrameTimer()->FUN_004a3810(0);
	sound->VTable0x0c();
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
int cGameManager::FUN_0040a600(char** p_path, int p_cd)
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

	if (g_unk0x5543f8.FUN_0040a600(&base, 1)) {
		sFileName name;
		sprintf(name.m_name, "%slanguage\\export.Swe", base);
		cFileCat::FUN_004a2500()->FUN_004a2d80(1, 1);
		if (cFile::FUN_004a2300(name.m_name)) {
			if (FUN_004a4bc0(name.m_name) == 4) {
				ok = 1;
			}
		}

		cFileCat::FUN_004a2500()->FUN_004a2d80(1, 0);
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

// The original imports SHGetFolderPathA directly from SHFOLDER.dll; the VC6 toolchain here has no
// import library for it, so this shim resolves it at run time with LoadLibrary / GetProcAddress
// (and leaves an empty string when the DLL or the export is missing).
typedef HRESULT(WINAPI* PFN_SHGetFolderPathA)(HWND, int, HANDLE, DWORD, LPSTR);

static HRESULT ShimSHGetFolderPathA(HWND p_owner, int p_folder, HANDLE p_token, DWORD p_flags, LPSTR p_path)
{
	static PFN_SHGetFolderPathA s_function;
	if (!s_function) {
		HMODULE module = LoadLibraryA("shfolder.dll");
		if (module) {
			s_function = (PFN_SHGetFolderPathA) GetProcAddress(module, "SHGetFolderPathA");
		}
	}

	if (!s_function) {
		p_path[0] = 0;
		return E_FAIL;
	}

	return s_function(p_owner, p_folder, p_token, p_flags, p_path);
}

// Writes "<My Documents>\Games\LEGO Racers 2" to p_path, creating the two directories when p_create
// is set. 0x8005 is CSIDL_PERSONAL | CSIDL_FLAG_CREATE.
// FUNCTION: LEGORACERS2 0x40a7d0
void cGameManager::FUN_0040a7d0(char* p_path, int p_create)
{
	ShimSHGetFolderPathA(0, 0x8005, 0, 0, p_path);
	strcat(p_path, "\\Games");
	if (p_create) {
		CreateDirectoryA(p_path, 0);
	}

	strcat(p_path, "\\LEGO Racers 2");
	if (p_create) {
		CreateDirectoryA(p_path, 0);
	}
}
