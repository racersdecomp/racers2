#include "speedconv.h"
#include "frontend.h"
#include "display.h"
#include "maths.h"
#include "app.h"
#include <math.h>
#include <stdio.h>
#include "foyerhotspot.h"
#include "minifigfactory.h"
#include "attractmode.h"
#include "chatbox.h"
#include "gamemanager.h"
#include "gameprogress.h"
#include "hudwidget.h"
#include "inputstate.h"
#include "laptimes.h"
#include "mousecursor.h"
#include "textpair.h"
#include "gameview.h"
#include "app.h"

class cPauseMode;
extern cPauseMode gPauseMode;
#ifndef G_UNK0x679FE0_DEFINED
#define G_UNK0x679FE0_DEFINED
#define g_unk0x679fe0 (*(int*) ((char*) &gPauseMode + 0x58)) // gPauseMode.m_paused (stubs.h)
#endif

// Static initialisers of this unit. 0x41c000/10 is the 2 pi pair from maths.h; 0x41c020 - 0x41c060 are the
// three pairs of gamestatics.h (noname, 1 / 0.5, 1 / 0.25); the rest follow in source order. Each
// pair is a jmp thunk plus the initialiser; the globals are at 0x561238 - 0x561758.
#include "gamestatics.h"
#include "racestart.h"
#include "aisupervisor.h"

// ci-ui merge: views forward inline to the real classes (gamenet.h cNetworkControl, controlconfig.h cControllerConfig).
#include "gamenet.h"
#include "controlconfig.h"
inline int sFeNetState::StartServer() { return ((cNetworkControl*) this)->StartServer(); }
inline void sFeNetState::StartTheRace() { ((cNetworkControl*) this)->StartTheRace(); }
inline void sFeNetState::StartClient() { ((cNetworkControl*) this)->StartClient(); }
inline void sFeNetState::SendPingResponse() { ((cNetworkControl*) this)->SendPingResponse(); }
inline void sFeNetState::NeitherServerNorClient() { ((cNetworkControl*) this)->NeitherServerNorClient(); }
inline int sFeNetState::ConnectToServer(int p_a) { return ((cNetworkControl*) this)->ConnectToServer(p_a); }
inline void sFeNetState::ServerStartingPreRace() { ((cNetworkControl*) this)->ServerStartingPreRace(); }
inline void sPageMode::Begin(int p_a, sVec2* p_pos, int p_player, const void* p_p1, const void* p_p2, int p_b)
{
	((cControllerConfig*) this)->Begin(p_a, (sHudVec2*) p_pos, p_player, (sCtlConfig*) p_p1, (sCtlConfig*) p_p2, p_b);
}
inline void sPageMode::FUN_00416a80(int p_value) { ((cControllerConfig*) this)->FUN_00416a80((sCtlConfig*) p_value); }

inline void sGamePlayer::FUN_0044abd0(int p_a)
{
	((cLegoRacer*) this)->FUN_0044abd0(p_a);
}

// sFeCtorPoint (a pair of floats with a constructor): frontend.h.

// sFeColour (a colour with a byte-wise constructor): frontend.h.

// Two colours built by one initialiser (highlight colours indexed by the screen style).
struct sFeColourPair {
	unsigned int m_v[2];
	sFeColourPair()
	{
		unsigned char* b = (unsigned char*) m_v;
		b[0] = 0xff;
		b[1] = 0xff;
		b[2] = 0xff;
		b[3] = 0xff;
		b[4] = 0xd2;
		b[5] = 0x78;
		b[6] = 0x14;
		b[7] = 0xff;
	}
};

// GLOBAL: LEGORACERS2 0x561750
const sFeCtorPoint g_unk0x561750(0.7f, 0.5f);

// GLOBAL: LEGORACERS2 0x561708
const sFeCtorPoint g_unk0x561708(0.5f, 0.45f);

// GLOBAL: LEGORACERS2 0x530294
const float g_unk0x530294 = 0.06f;

// GLOBAL: LEGORACERS2 0x530298
const float g_unk0x530298 = 0.06f;

// 0x5302f8 (2.5f, shared constant pool): used as a literal.

// Layout values of CreateMenu (it copies them into locals).
// GLOBAL: LEGORACERS2 0x53029c
const float g_unk0x53029c = 0.1f;

// GLOBAL: LEGORACERS2 0x5302a0
const float g_unk0x5302a0 = 0.5f;

// GLOBAL: LEGORACERS2 0x5302a4
const float g_unk0x5302a4 = 0.7f;

// GLOBAL: LEGORACERS2 0x5302a8
const float g_unk0x5302a8 = 0.7f;

// GLOBAL: LEGORACERS2 0x56123c
float g_unk0x56123c = -(g_unk0x530298 * 0.5f + g_unk0x530294 * 2.5f);

// GLOBAL: LEGORACERS2 0x561728
const sFeCtorPoint g_unk0x561728(0.5f, 0.95f);

// GLOBAL: LEGORACERS2 0x561758
sFeCtorPoint MenuTabOffset(0.04f, 0.02f);

// GLOBAL: LEGORACERS2 0x561714
sFeColour NiceRedColour(0x62, 0x6a, 0xff, 0xff);

// GLOBAL: LEGORACERS2 0x561238
sFeColour NiceBlueColour(0xc8, 0x6a, 0x62, 0xff);

// GLOBAL: LEGORACERS2 0x561700
sFeColour GreyedOutColour(0xff, 0xff, 0xff, 0x80);

// GLOBAL: LEGORACERS2 0x561748
const sFeColourPair g_unk0x561748;

// GLOBAL: LEGORACERS2 0x561720
const sFeCtorPoint g_unk0x561720(0.3f, 0.5f);

// The page placeholders are allocated by the front-end with the sizes the original passes to operator new.
#define FE_SIZE_CHECK(name, cls, size) typedef char name[(sizeof(cls) == (size)) ? 1 : -1]
FE_SIZE_CHECK(chkVolume, cDial, 0x70);
FE_SIZE_CHECK(chkChoice, cYesNo, 0x6c);
FE_SIZE_CHECK(chkUnk60, cPostRaceInfo, 0x60);
FE_SIZE_CHECK(chkSlider, cSlider, 0x88);
FE_SIZE_CHECK(chkToggle, cOnOff, 0x50);
FE_SIZE_CHECK(chkNumber, cNumberSelect, 0x5c);
FE_SIZE_CHECK(chkList, cStringSelect, 0xac);
FE_SIZE_CHECK(chkChoiceNumber, cMiniFigSelect, 0x12c);
FE_SIZE_CHECK(chkBlob, cCarSelect, 0x1c8);
FE_SIZE_CHECK(chkFlag, sPageFlag, 0x1fc);
FE_SIZE_CHECK(chkMode, sPageMode, 0x18c);
FE_SIZE_CHECK(chkUnk88, cLobbyDetailsDisplay, 0x88);
FE_SIZE_CHECK(chkUnkC4, cLeagueTracks, 0xc4);
FE_SIZE_CHECK(chkSettings, sGameSettings, 0x7fbc);

// The Game Manager members this unit reads (0x554470 cSecondaryManager, 0x554488, 0x5544b0, 0x5544c4, 0x554484,
// 0x5544c0) and the settings / game state blocks at 0x554528 / 0x55c4e4 (manager +0x130 / +0x80ec, reached
// through gpGameData / gpRaceData): gmglobals.h, gamemanager.h, terrain.h.
// 0x53ee34 / 0x53ee48 / 0x53ee64 (tables): stubs_ui.cpp.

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
const char* g_unk0x53ed7c[46] = {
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
int g_unk0x53ee34[5] = { 7, 8, 7, 8, 6 };

// GLOBAL: LEGORACERS2 0x53ee48
int g_unk0x53ee48[5] = { 0, 7, 16, 23, 31 };


// GLOBAL: LEGORACERS2 0x53ee5c
int g_unk0x53ee5c[2] = {15, 37};

// 26 entries: gamemanager.h reads the table from its second entry (0x53ee68).
// GLOBAL: LEGORACERS2 0x53ee64
int g_unk0x53ee64[26] = { 2, 2, 3, 3, 3, 0, 2, 3, 3, 3, 2, 3, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 3, 4, 3 };

// GLOBAL: LEGORACERS2 0x53eecc
const char* g_unk0x53eecc = "Saved Games";

// GLOBAL: LEGORACERS2 0x53eed0
const char* g_unk0x53eed0 = "GameSave";

// GLOBAL: LEGORACERS2 0x53eed4
int g_unk0x53eed4[8] = { 0, 5, 2, 1, 3, 7, 6, 4 };

// GLOBAL: LEGORACERS2 0x53eef4
int g_unk0x53eef4[8] = { 53, 54, 55, 56, 57, 58, 59, 60 };


// GLOBAL: LEGORACERS2 0x5302ac
extern const float g_unk0x5302ac = 0.5f;

// 0x530380 (1 / 6) is a shared __real constant (hud.cpp uses it too): not annotated, a literal below.

// 0x530384 (0.18666667) is a literal in 0x41d360 (memory operand of fadd).

// FUNCTION: LEGORACERS2 0x41c310
cMenuManager::cMenuManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_depth(0), m_screen(tMenuTypeInvalid), m_target(tMenuTypeInvalid), m_unk0x1a4(0), m_state(0), m_unk0x1d8(0),
	  m_unk0x1dc(0), m_unk0x1e0(0), m_unk0x1e8(0), m_unk0x1ec(0), m_unk0x204(0), m_unk0x208(0), m_unk0x20c(0),
	  m_unk0x210(0), m_unk0x214(-1), m_unk0x218(3), m_unk0x21c(0), m_unk0x220(-1.0f, -1.0f),
	  m_unk0x228(-1), m_numTexts(0), m_sprite(0)
{
	int i;
	for (i = 0; i < 14; i++) {
		m_texts[i] = 0;
	}
	for (i = 0; i < 18; i++) {
		pMenuItems[i] = 0;
	}
}

// SYNTHETIC: LEGORACERS2 0x41c400
// cMenuManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x41c420
cMenuManager::~cMenuManager()
{
}

// FUNCTION: LEGORACERS2 0x41c430
void cMenuManager::InitialiseObject()
{
	cObject::InitialiseObject();

	sFrontEndTextDesc desc;
	sFrontEndPoint corner;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	corner.m_x = 0.0f;
	corner.m_y = 0.0f;
	desc.m_clip[0] = corner;
	corner.m_x = 1.0f;
	corner.m_y = 1.0f;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[1] = corner;
	desc.m_font = 0;
	desc.m_layer = 9;
	for (int i = 0; i < 14; i++) {
		m_texts[i] = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
	}
}

// FUNCTION: LEGORACERS2 0x41c4d0
void cMenuManager::ShutDownObject()
{
	for (int i = 13; i >= 0; i--) {
		m_texts[i]->Free();
	}
	cObject::ShutDownObject();
}

// The texture handle and its rectangle as 0x41c500 builds them (one constructor from two vector temporaries).
struct sFrontEndTexInit {
	sFrontEndTexInit(int p_texture, const sVec2& p_uv0, const sVec2& p_uv1) : m_texture(p_texture)
	{
		m_uv0 = p_uv0;
		m_uv1 = p_uv1;
	}

	int m_texture; // 0x00
	sVec2 m_uv0;   // 0x04
	sVec2 m_uv1;   // 0x0c
};

// FUNCTION: LEGORACERS2 0x41c500
void cMenuManager::ModeInitialise(int p_flag)
{
	g_unk0x554488->LoadMenuTextures(p_flag);
	CreateMenuItems(p_flag);
	g_unk0x554470->m_unk0x84->Begin((eMBMMode) ((p_flag != 0) + 1)); // tMBMModeSecondaries / tMBMModeRace

	sFrontEndSpriteDesc desc;
	*(sFrontEndTexInit*) &desc.m_texture = sFrontEndTexInit(-1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	desc.m_mode = 1;
	desc.m_layer = 8;
	m_sprite = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
	m_sprite->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x41c680
void cMenuManager::ModeShutDown(int p_flag)
{
	if (m_sprite) {
		m_sprite->Free();
		m_sprite = 0;
	}
	g_unk0x554470->m_unk0x84->End();
	DestroyMenuItems(p_flag);
	g_unk0x554488->RemoveMenuTextures(p_flag);
}

// FUNCTION: LEGORACERS2 0x41c6d0
void cMenuManager::FixUpFonts()
{
	sHudFontHolder* fonts = g_unk0x5544c4;
	cFont* largeFont = fonts->m_unk0x08;
	cFont* smallFont = fonts->m_font;
	for (int i = 0; i < 14; i++) {
		cFont* font = (i == 6) ? smallFont : largeFont;
		if (m_texts[i]) {
			m_texts[i]->SetFont(font);
		}
	}
}

// FUNCTION: LEGORACERS2 0x41c710
void cMenuManager::CreateMenuItems(int p_flag)
{
	CreateUbiquitousMenuItems();
	if (p_flag == 0) {
		CreateSecondaryOnlyMenuItems();
	}
}

// FUNCTION: LEGORACERS2 0x41c730
void cMenuManager::DestroyMenuItems(int p_flag)
{
	if (p_flag == 0) {
		DestroySecondaryOnlyMenuItems();
	}
	DestroyUbiquitousMenuItems();
}

// FUNCTION: LEGORACERS2 0x41c750
void cMenuManager::CreateUbiquitousMenuItems()
{
	cFont* font = g_unk0x5544c4->m_unk0x08;
	cMenuItem* page;

	page = new cDial;
	pMenuItems[0] = page;
	page->Initialise(font);

	page = new cYesNo;
	pMenuItems[1] = page;
	page->Initialise(font);

	page = new cPostRaceInfo;
	pMenuItems[2] = page;
	page->Initialise(font);

	m_unk0x20c = new cYesNo;
	m_unk0x20c->Initialise(font);
}

// FUNCTION: LEGORACERS2 0x41c810
void cMenuManager::DestroyUbiquitousMenuItems()
{
	if (m_unk0x20c) {
		m_unk0x20c->ShutDown();
		delete m_unk0x20c;
		m_unk0x20c = 0;
	}

	for (int i = 2; i >= 0; i--) {
		if (pMenuItems[i]) {
			pMenuItems[i]->ShutDown();
			delete pMenuItems[i];
			pMenuItems[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x41c890
void cMenuManager::CreateSecondaryOnlyMenuItems()
{
	cFont* font = g_unk0x5544c4->m_unk0x08;
	cMenuItem* page;
	int i;

	for (i = 3; i < 7; i++) {
		page = new cSlider;
		pMenuItems[i] = page;
		page->Initialise(font);
	}

	page = new cOnOff;
	pMenuItems[7] = page;
	page->Initialise(font);

	page = new cNumberSelect;
	pMenuItems[8] = page;
	page->Initialise(font);

	page = new cStringSelect;
	pMenuItems[9] = page;
	page->Initialise(font);

	page = new cMiniFigSelect;
	pMenuItems[10] = page;
	page->Initialise(font);

	page = new cCarSelect;
	pMenuItems[11] = page;
	page->Initialise(font);

	page = new sPageFlag;
	pMenuItems[12] = page;
	page->Initialise(font);

	page = (sPageMode*) new cControllerConfig;
	pMenuItems[13] = page;
	page->Initialise(font);

	for (i = 14; i < 17; i++) {
		page = new cLobbyDetailsDisplay;
		pMenuItems[i] = page;
		page->Initialise(font);
	}

	pMenuItems[17] = new cLeagueTracks;
	pMenuItems[17]->Initialise(font);
}

// FUNCTION: LEGORACERS2 0x41cab0
void cMenuManager::DestroySecondaryOnlyMenuItems()
{
	for (int i = 17; i >= 3; i--) {
		if (pMenuItems[i]) {
			pMenuItems[i]->ShutDown();
			delete pMenuItems[i];
			pMenuItems[i] = 0;
		}
	}
}

// GLOBAL: LEGORACERS2 0x530284
const float g_unk0x530284 = 0.5f;

// FUNCTION: LEGORACERS2 0x41caf0
unsigned int cMenuManager::UpdateMenu(float p_dt, eMenuControllers p_item, sEdgeControlData* p_extra, cSecondaryControls* p_input)
{
	int depth = m_depth;
	if (depth > 0 && p_item != Level(depth).m_item) {
		return 0;
	}
	m_unk0x1a4 = 1;
	unsigned int result;
	int active = 1;
	if (depth == 0 && m_unk0x208 == 0) {
		active = 0;
	}
	if ((m_unk0x1e0 & 1) != 0) {
		active = 0;
	}
	if (m_state != 0) {
		active = 0;
	}
	sEdgeControlData rect;
	FUN_inline_ClearInput(&rect);
	if (p_input != 0) {
		for (int i = 0; i <= 2; i++) {
			if (p_input->IsControllerActive(i)) {
				rect.MergeControlData(p_input->GetEdgeControlData(i));
			}
		}
	}
	if (p_extra != 0) {
		rect.MergeControlData(p_extra);
	}
	cMouseControl* mouse = g_unk0x554470->m_cursor;
	if (mouse != 0) {
		mouse->SetCursorActive(0);
	}
	m_unk0x228 = -1;
	if ((m_unk0x1e0 & 2) != 0 && (rect.m_pressed != 0 || (mouse != 0 && mouse->m_enabled != 0 && mouse->m_pressed != 0))) {
		FUN_00422fa0(0);
		g_unk0x554470->m_unk0x8c->End();
		return 0;
	}
	if (m_unk0x1e4 != 0) {
		if (rect.m_pressed == 0) {
			m_unk0x1e4 = 0;
		} else {
			active = 0;
		}
	}
	if (m_unk0x208 != 0 && active != 0) {
		// A pop-up choice page is open: it takes the input.
		int choice = -1;
		result = 0;
		int r = m_unk0x20c->Update(&choice, &rect);
		bool accept = (rect.m_pressed & 1) != 0 || r == 2;
		if (accept || (rect.m_pressed & 0x202) != 0) {
			if (accept) {
				m_unk0x210 = m_unk0x20c->m_selected;
				choice = 0;
			} else {
				m_unk0x210 = 0;
				choice = 1;
			}
			m_unk0x20c->End();
			int mode = m_unk0x214;
			m_unk0x208 = 0;
			m_unk0x214 = -1;
			switch (mode) {
			case 0:
				if (m_unk0x210 != 0) {
					result = 5;
				} else {
					result = 0;
				}
				break;
			case 1:
				if (m_unk0x210 != 0) {
					g_unk0x554484->StartLoadedAdventure();
					FinishMenu(1);
					m_unk0x1d8 = 4;
				} else {
					result = 0;
				}
				break;
			case 2:
				if (m_unk0x210 != 0) {
					gpRaceData->m_unk0x1a70[0] = 0;
					gpRaceData->m_unk0x1a70[1] = 0;
					gpRaceData->m_unk0x0c = gpRaceData->m_kind[0];
					gpRaceData->m_unk0x10 = gpRaceData->m_item[0];
					gpRaceData->m_unk0x14 = gpRaceData->m_value[0];
					FinishMenu(1);
					m_unk0x1d8 = 1;
				} else {
					result = 0;
				}
				break;
			default:
				result = 0xe;
				break;
			}
		}
		if (choice != -1) {
			PlayMenuSound(choice);
		}
		return result;
	}
	if (m_numTexts == 0 && m_state == 0) {
		return 0;
	}
	int clickLeft;
	int clickRight;
	if (active != 0) {
		int sel;
		if (m_depth == 0) {
			sel = -1;
		} else {
			sel = Selected(m_depth);
		}
		int cur = sel;
		int step = 0;
		if ((rect.EdgeAxesBits & 8) != 0) {
			step = 1;
		} else if ((rect.EdgeAxesBits & 4) != 0) {
			step = -1;
		}
		clickLeft = 0;
		clickRight = 0;
		// The original reads the cursor here without a null check.
		if (mouse->m_enabled == 0) {
			mouse = 0;
		} else {
			if ((mouse->m_pressed & 1) != 0) {
				clickLeft = 1;
			}
			if ((mouse->m_pressed & 2) != 0) {
				clickRight = 1;
			}
			for (int i = 0; i <= 5; i++) {
				if (IsOptionValid(i) != 0 && mouse->IsCursorWithinStringBounds(m_texts[i]) != 0) {
					m_unk0x228 = i;
					break;
				}
			}
			float pos[2];
			mouse->GetCursorPosition((sVec2*) pos);
			bool mouseMoved = FUN_inline_AbsBits(m_unk0x220.m_x - pos[0]) > 0.0001f || FUN_inline_AbsBits(m_unk0x220.m_y - pos[1]) > 0.0001f;
			if (mouseMoved) {
				if (m_unk0x228 != -1) {
					step = m_unk0x228 - sel;
				}
				m_unk0x220.m_x = pos[0];
				m_unk0x220.m_y = pos[1];
			}
			if (clickLeft != 0 && m_unk0x228 != -1) {
				step = m_unk0x228 - sel;
			}
		}
		int moved = 0;
		if (step != 0) {
			do {
				cur += step;
				if (cur < 0) {
					cur = 5;
				} else if (cur > 5) {
					cur = 0;
				}
			} while (IsOptionValid(cur) == 0);
			if (cur != sel) {
				HighlightItem(sel, 0);
				HighlightItem(cur, 1);
				Selected(m_depth) = cur;
				PlayMenuSound(3);
				UpdateMenuTab(0);
				moved = 1;
			}
		}
		if (!moved) {
			int hit; // both written by UpdateLeftRightMenuItems first (the original has no initialisers)
			int item;
			int result = UpdateLeftRightMenuItems(&rect, &hit, &item);
			if (hit != 0 && item != -1) {
				PlayMenuSound(item);
			}
			if (result != 0) {
				goto finish;
			}
		}
		if ((rect.m_pressed & 1) != 0 || (clickLeft != 0 && m_unk0x228 == cur)) {
			if (SelectMenuItem() != 0) {
				PlayMenuSound(0);
				goto finish;
			}
		}
		if ((rect.m_pressed & 0x202) != 0 || clickRight != 0) {
			if (CanCancelMenu() != 0) {
				PopMenu(0, 1);
				PlayMenuSound(1);
				goto finish;
			}
		}
		if (m_screen == 0x23 || m_screen == 0x24) {
			if ((rect.m_pressed & 0x42) != 0) {
				PopMenu(0, 1);
				PlayMenuSound(1);
				m_unk0x1d8 = 7;
			}
		}
		else if (m_screen == 1) {
			if ((rect.m_pressed & 0x42) != 0) {
				int old;
				if (m_depth == 0) {
					old = -1;
				} else {
					old = Selected(m_depth);
				}
				HighlightItem(old, 0);
				HighlightItem(5, 1);
				Selected(m_depth) = 5;
				if (SelectMenuItem() != 0) {
					PlayMenuSound(0);
				}
			}
		}
	}
finish:
	UpdateDynamicMenuOptions(&rect);
	result = 0;
	if (m_state != 0) {
		result = UpdateMenuFade(p_dt);
	}
	else if (mouse != 0 && m_unk0x228 != -1) {
		mouse->SetCursorActive(1);
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x41d100
int cMenuManager::UpdateMenuFade(float p_dt)
{
	int result = 0;
	p_dt = p_dt + m_timer;
	m_timer = p_dt;
	if (m_state == 1 && p_dt >= g_unk0x530284 * 0.5f) {
		RemoveMenu(0);
		if (m_depth > 0) {
			m_screen = m_target;
			if (m_target != -1) {
				CreateMenu(m_target, Selected(m_depth));
			}
		}
		m_state = 2;
		m_timer = m_timer - g_unk0x530284 * 0.5f;
	}

	if (m_state == 2 && g_unk0x530284 * 0.5f <= m_timer) {
		result = m_unk0x1d8;
		m_state = 0;
		m_timer = 0;
		m_unk0x1d8 = 0;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x41d1e0
void cMenuManager::UpdateMenuTab(int p_flag)
{
	if (m_unk0x1dc != 0) {
		sVec2 size;
		sVec2 max;
		sVec2 pos;
		pos.m_x = m_unk0x1c0;
		pos.m_y = m_unk0x1bc;
		pos.m_x = MenuTabOffset.m_x + pos.m_x;
		pos.m_y = MenuTabOffset.m_y + pos.m_y;
		if (p_flag != 0) {
			max.m_x = 0.0f;
			max.m_y = 0.0f;
			for (int i = 0; i <= 5; i++) {
				if (m_texts[i]->m_text[0] != 0) {
					SetUpMenuTab(0, m_screen, i, (float*) &pos, (float*) &size);
					if (size.m_x > max.m_x) {
						max.m_x = size.m_x;
					}
					if (size.m_y > max.m_y) {
						max.m_y = size.m_y;
					}
				}
			}
			size = max;
			*(sVec2*) &m_unk0x1c8 = pos;
			*(sVec2*) &m_unk0x1d0 = pos;
			*(sVec2*) &m_unk0x1d0 += max;
		} else {
			size = *(sVec2*) &m_unk0x1d0;
			size.m_x = size.m_x - m_unk0x1c8;
			size.m_y = size.m_y - m_unk0x1cc;
		}
		SetUpMenuTab(1, m_screen, Selected(m_depth), (float*) &pos, (float*) &size);
	}
}

// Lays out (p_a == 0: measures only) or places (p_a == 1) the texts and the sprite of the current
// screen at p_pos; p_size receives the extent.
/// A 24-byte record (name + lap time) copied out of the records table.
struct sFeRecord24 {
	int m_v[6];
};

// FUNCTION: LEGORACERS2 0x41d360
void cMenuManager::SetUpMenuTab(int p_a, eMenuType p_b, int p_c, float* p_pos, float* p_size)
{
	if (m_unk0x1dc == 0) {
		return;
	}
	char* table = (char*) g_unk0x554488;
	if (p_a == 0) {
		*(sVec2*) p_size = sVec2(0.0f, 0.0f);
	}
	float top = 0.0f;
	sFrontEndPoint ext;
	ext.m_x = 0.0f;
	ext.m_y = 0.0f;
	int count = 9;
	sFeTex5 tex;
	float yoff;
	sFeRecord24 name;
	int id;
	switch (m_screen) {
	case 0x1c: {
		sFrontEndPoint at;
		at = *(sVec2*) p_pos;
		at.m_x = p_size[0] * 0.5f + at.m_x;
		count = 10;
		cTextString* title = m_texts[9];
		switch (gpRaceData->m_unk0x08) {
		case -1:
			id = 0x69;
			break;
		case 0:
			id = 0x68;
			break;
		case 2:
			id = 0x78;
			break;
		case 5:
			id = 0x6a;
			break;
		default:
			id = -1;
			break;
		}
		title->FUN_004b3b10(id, 9, 0);
		title->SetScale(g_unk0x5302ac);
		title->SetPosition((sVec2*) &at, -1);
		sGameState* state = gpRaceData;
		int index = state->m_unk0x0c;
		if (state->m_unk0x08 == 2) {
			index = state->m_kind[state->m_unk0x1a70[0]];
		}
		tex = *(sFeTex5*) (table + 0x147c + index * 0x14);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.02f;
		if ((state->m_unk0x08 == 5 || state->m_unk0x08 == -1) && p_c >= 0 && p_c <= 4) {
			at = *(sVec2*) p_pos;
			float ilm = at.m_x;
			at.m_x = p_size[0] * 0.5f + ilm;
			at.m_y += 0.18666667f;
			cTextString* label = m_texts[10];
			label->FUN_004b3b10(0xa6, 5, 0);
			label->SetScale(g_unk0x5302ac);
			label->SetPosition((sVec2*) &at, -1);
			at.m_y = at.m_y + 0.02f;
			name = *(sFeRecord24*) gpGameData->FUN_inline_Records()->GetBestLapTime(
				gpRaceData->m_unk0x0c, p_c + 1);
			cTimerText timeText(*(float*) &name.m_v[5], ':');
			cTextString* time = m_texts[11];
			time->FUN_004b3b70(timeText.m_text, 5, 0);
			time->SetScale(g_unk0x5302ac);
			time->SetPosition((sVec2*) &at, -1);
			at.m_y = at.m_y + 0.03f;
			count = 0xd;
			cTextString* who = m_texts[12];
			who->FUN_004b3980((const wchar_t*) name.m_v, 1, 0);
			who->SetScale(g_unk0x5302ac);
			who->SetPosition((sVec2*) &at, -1);
		} else {
			m_texts[10]->FUN_004b3b10(-1, 0, 0);
			m_texts[11]->FUN_004b3b10(-1, 0, 0);
			m_texts[12]->FUN_004b3b10(-1, 0, 0);
			m_texts[13]->FUN_004b3b10(-1, 0, 0);
		}
		break;
	}
	case 0x1e: {
		sGameState* state = gpRaceData;
		tex = *(sFeTex5*) (table + 0x147c + state->m_unk0x0c * 0x14);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.0f;
		if (p_c >= 0 && p_c <= 4) {
			sFrontEndPoint at;
			at = *(sVec2*) p_pos;
			at.m_x = p_size[0] * 0.5f + at.m_x;
			at.m_y = at.m_y + 0.16666667f;
			name = *(sFeRecord24*) gpGameData->FUN_inline_Records()->GetBestBonusTime(gpRaceData->m_unk0x0c, p_c);
			cTimerText timeText(*(float*) &name.m_v[5], ':');
			count = 10;
			cTextString* text = m_texts[9];
			text->FUN_004b3b10(0xaf, 5, 0);
			text->FUN_004b3d00(timeText.m_text, 1);
			text->SetScale(g_unk0x5302ac);
			text->SetPosition((sVec2*) &at, -1);
		} else {
			m_texts[9]->FUN_004b3b10(-1, 0, 0);
		}
		break;
	}
	case 0x1a: {
		cLeagueTracks* page = (cLeagueTracks*) pMenuItems[17];
		sVec2 min = page->m_boundsMin;
		*(sVec2*) p_size = page->m_boundsMax;
		p_size[0] = p_size[0] - min.m_x;
		p_size[1] = p_size[1] - min.m_y;
		top = p_size[1] + p_pos[1];
		sFrontEndPoint at;
		at = *(sVec2*) p_pos;
		at.m_x = p_size[0] * 0.5f + at.m_x;
		page->SetNewPosition((sVec2*) &at);
		goto measure;
	}
	case 0x22: {
		sFrontEndPoint at;
		at = *(sVec2*) p_pos;
		at.m_x = p_size[0] * 0.5f + at.m_x;
		count = 10;
		cTextString* title = m_texts[9];
		switch (gpRaceData->m_unk0x08) {
		case -1:
			id = 0x69;
			break;
		case 0:
			id = 0x68;
			break;
		case 2:
			id = 0x78;
			break;
		case 5:
			id = 0x6a;
			break;
		case 4:
			id = 0x141;
			break;
		case 3:
			id = 0x79;
			break;
		default:
			id = -1;
			break;
		}
		title->FUN_004b3b10(id, 9, 0);
		m_texts[9]->SetScale(g_unk0x5302ac);
		title->SetPosition((sVec2*) &at, -1);
		sGameState* state = gpRaceData;
		tex = *(sFeTex5*) (table + 0x147c + state->m_unk0x0c * 0x14);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.02f;
		at = *(sVec2*) p_pos;
		at.m_x = p_size[0] * 0.5f + at.m_x;
		at.m_y += 0.18666667f;
		int type = state->m_unk0x08;
		if (type != 3) {
			char digits[4];
			digits[0] = 0;
			if (type == 4) {
				id = (state->m_unk0x10 != 1) + 0xad;
			} else {
				int base;
				switch (state->m_unk0x0c) {
				case 1:
					base = 0x8d;
					break;
				case 2:
					base = 0x97;
					break;
				case 3:
					base = 0x9c;
					break;
				case 4:
					base = 0xa1;
					break;
				default:
					base = 0x92;
					break;
				}
				id = base - 1 + state->m_unk0x10;
				if (type != 5) {
					int value = ((int*) gpGameData)[state->m_unk0x10 + (state->m_unk0x0c + 2) * 5];
					digits[0] = (char) (value / 10 % 10 + '0');
					digits[1] = (char) (value % 10 + '0');
					digits[2] = 0;
				}
			}
			count = 0xb;
			cTextString* detail = m_texts[10];
			detail->FUN_004b3b10(id, 5, 0);
			if (digits[0] != 0) {
				detail->FUN_004b3d00(digits, 1);
			}
			detail->SetScale(g_unk0x5302ac);
			detail->SetPosition((sVec2*) &at, -1);
		}
		break;
	}
	case 0xd:
	case 0xe:
		tex = *(sFeTex5*) (table + 0xd4c);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.0f;
		break;
	default:
		return;
	}
	if (tex.m_v[0] != -1) {
		sFrontEndPoint at;
		at = *(sVec2*) p_pos;
		float y = at.m_y + yoff;
		if (p_a != 0) {
			at.m_x = p_size[0] * 0.5f + at.m_x;
			at.m_y = ext.m_y * 0.5f + y;
			m_sprite->SetPosition((sVec2*) &at);
			m_sprite->SetSize((sVec2*) &ext);
			*(sFeTex5*) &m_sprite->m_desc.m_mat.m_texture = tex;
			m_sprite->SetVisibility(1);
		} else {
			if (ext.m_x > p_size[0]) {
				p_size[0] = ext.m_x;
			}
			float bottom = y + ext.m_y;
			if (bottom > 0.0f) {
				top = bottom;
			}
		}
	}
measure:
	for (int i = 9; i < count; i++) {
		cTextString* text = m_texts[i];
		if (text->m_text[0] != 0) {
			sFrontEndPoint lo;
			sFrontEndPoint hi;
			text->GetStringBounds((sVec2*) &lo, (sVec2*) &hi);
			float width = hi.m_x - lo.m_x;
			if (width > p_size[0]) {
				p_size[0] = width;
			}
			if (hi.m_y > top) {
				top = hi.m_y;
			}
		}
	}
	p_size[1] = top - p_pos[1];
}

// FUNCTION: LEGORACERS2 0x41dbf0
void cMenuManager::PushMenu(eMenuType p_screen, eMenuControllers p_item, int p_transient)
{
	if (m_depth > 0) {
		SaveMenuData();
	}
	if (p_item == -1 && m_depth > 0) {
		p_item = Level(m_depth).m_item;
	}
	Level(m_depth + 1).m_screen = p_screen;
	Level(m_depth + 1).m_item = p_item;
	Level(m_depth + 1).m_transient = p_transient;
	Selected(m_depth + 1) = 0;
	if (m_unk0x21c) {
		Level(m_depth + 1).m_style = m_unk0x21c;
	} else {
		Level(m_depth + 1).m_style = m_unk0x218;
	}
	m_state = 1;
	m_timer = 0;
	m_depth++;
	m_target = p_screen;
	m_unk0x21c = 0;
}

// FUNCTION: LEGORACERS2 0x41dcc0
void cMenuManager::PopMenu(int p_flag, int p_count)
{
	if (m_depth >= p_count) {
		if (p_flag) {
			SaveMenuData();
		}
		m_state = 1;
		m_depth -= p_count;
		m_timer = 0;
		if (m_depth > 0 && Level(m_depth + 1).m_transient == 0) {
			m_target = Level(m_depth).m_screen;
		} else {
			m_target = tMenuTypeInvalid;
		}
	}
}

// FUNCTION: LEGORACERS2 0x41dd30
void cMenuManager::ClearMenuStack()
{
	do {
		if (m_depth >= 1) {
			m_depth--;
		} else {
			return;
		}
	} while (Level(m_depth + 1).m_transient == 0);
}

// FUNCTION: LEGORACERS2 0x41dd50
void cMenuManager::FUN_0041dd50(eMenuType p_screen, eMenuControllers p_item)
{
	m_screen = tMenuTypeInvalid;
	m_unk0x1a4 = 0;
	PushMenu(p_screen, p_item, 1);
}

// FUNCTION: LEGORACERS2 0x41dd80
void cMenuManager::StartNewRootMenu(eMenuType p_screen)
{
	RemoveMenu(1);
	ClearMenuStack();
	FUN_0041dd50(p_screen, tMenuControlSecondaries);
}

// FUNCTION: LEGORACERS2 0x41ddb0
void cMenuManager::RestartMenu(eMenuControllers p_flag, eMenuType p_screen)
{
	if (p_screen != -1) {
		int depth = m_depth;
		sFrontEndLevel* level = &Level(depth);
		while (level->m_screen != p_screen) {
			depth--;
			level--;
			if (depth <= 0) {
				return;
			}
			if (level[1].m_transient != 0) {
				return;
			}
		}
		m_depth = depth;
	}
	m_state = 1;
	m_timer = 0;
	if (m_depth > 0) {
		eMenuType screen = Level(m_depth).m_screen;
		m_target = screen;
		m_unk0x1a4 = 0;
		return;
	}
	m_target = tMenuTypeInvalid;
	m_unk0x1a4 = 0;
}

// FUNCTION: LEGORACERS2 0x41de40
int cMenuManager::CanCancelMenu()
{
	if (m_unk0x1e8 == 0 || m_depth < 2 || Level(m_depth).m_transient != 0) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x41de70
void cMenuManager::FinishMenu(int p_flag)
{
	RemoveMenu(1);
	if (p_flag) {
		ClearMenuStack();
	}
	m_state = 1;
	m_timer = 0;
	m_target = tMenuTypeInvalid;
	gPauseMode.CleanupPossiblePauseLock();
}

// GLOBAL: LEGORACERS2 0x5302b0
extern const int LanguageTablePAL[16] = {0, 576, 1, 578, 2, 574, 4, 579, 5, 581, 6, 580, 7, 582, 8, 577};

// GLOBAL: LEGORACERS2 0x5302f0
extern const int LanguageTableNTSC[2] = {3, 574};

// Builds the screen p_screen: sets up the overlay texts, the menu pages and the layout, selects
// item p_selected (moving on to the next usable one).
// FUNCTION: LEGORACERS2 0x41dec0
void cMenuManager::CreateMenu(eMenuType p_screen, int p_selected)
{
	int style = -1;
	int i;

	m_unk0x218 = Level(m_depth).m_style;
	m_unk0x1b0 = *(sVec2*) &g_unk0x561750;
	if (p_screen >= 0x23 && p_screen <= 0x28) {
		m_unk0x1b0 = *(sVec2*) &g_unk0x561708;
	}
	// The layout values are copied into locals (the screens below change some of them).
	float titleOffset = g_unk0x56123c;
	float titleScale = g_unk0x5302a0;
	float titleGap = g_unk0x530298;
	float rowGap = g_unk0x530294;
	float tail = g_unk0x53029c;
	float hintScale = g_unk0x5302a4;
	float helpScale = g_unk0x5302a8;
	sVec2 helpPos = *(sVec2*) &g_unk0x561728;
	int rec[4];
	m_unk0x1dc = 0;
	m_unk0x1e8 = 1;
	m_unk0x228 = -1;
	m_unk0x1ec = 0;
	m_unk0x1e0 = 0;
	for (i = 0; i < 5; i++) {
		m_unk0x1f0[i] = 0;
	}
	m_unk0x1e4 = 1;
	switch (p_screen) {
	case 0:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0x1de, 0, 0);
		m_texts[1]->FUN_004b3b10(0x1df, 0, 0);
		m_texts[2]->FUN_004b3b10(5, 0, 0);
		m_texts[3]->FUN_004b3b10(0x1e0, 0, 0);
		gpRaceData->m_unk0x04 = 0;
		gpRaceData->m_unk0x00 = -1;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(3);
		break;
	case 1:
		m_unk0x1ec = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x8c, 0, 0);
		m_texts[0]->FUN_004b3b10(0x64, 0, 0);
		m_texts[1]->FUN_004b3b10(0x65, 0, 0);
		m_texts[2]->FUN_004b3b10(0x11, 0, 0);
		m_texts[3]->FUN_004b3b10(0xf, 0, 0);
		m_texts[4]->FUN_004b3b10(0x66, 0, 0);
		m_texts[5]->FUN_004b3b10(0x34b, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x04 = 0;
		gpRaceData->m_unk0x00 = -1;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(3);
		g_unk0x5544c0->StartTimer();
		break;
	case 2:
		m_unk0x1ec = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x64, 0, 0);
		m_texts[0]->FUN_004b3b10(0x67, 0, 0);
		m_texts[1]->FUN_004b3b10(0x68, 0, 0);
		m_texts[2]->FUN_004b3b10(0x69, 0, 0);
		m_texts[3]->FUN_004b3b10(0x6a, 0, 0);
		m_texts[4]->FUN_004b3b10(0x141, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x04 = 0;
		gpRaceData->m_unk0x00 = 0;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(1);
		break;
	case 3:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x65, 0, 0);
		m_texts[0]->FUN_004b3b10(0x75, 0, 0);
		m_texts[1]->FUN_004b3b10(0x77, 0, 0);
		if (FE_NET->m_unk0x58 != 7) {
			m_unk0x1f0[1] = 1;
		}
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x00 = -1;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(3);
		break;
	case 4:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x11, 0, 0);
		m_texts[0]->FUN_004b3b10(0x12, 0, 0);
		m_texts[1]->FUN_004b3b10(0x13, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		break;
	case 5:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0xf, 0, 0);
		m_texts[0]->FUN_004b3b10(0x7b, 0, 0);
		m_texts[1]->FUN_004b3b10(0x7c, 0, 0);
		m_texts[2]->FUN_004b3b10(0x7a, 0, 0);
		if (GetApp()->VTable0x7c() == 0) {
			m_texts[3]->FUN_004b3b10(0x23d, 0, 0);
		}
		m_texts[4]->FUN_004b3b10(10, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		break;
	case 6:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x66, 0, 0);
		m_texts[0]->FUN_004b3b10(0x83, 0, 0);
		m_texts[1]->FUN_004b3b10(0x19, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		break;
	case 7: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10((m_unk0x204 == 1 || m_unk0x204 == 2) ? 0x83 : 0x19, 0, 0);
		m_texts[0]->FUN_004b3b10(0x31e, 0, 0);
		m_texts[0]->FUN_004b3d00("1", 1);
		m_texts[1]->FUN_004b3b10(0x31e, 0, 0);
		m_texts[1]->FUN_004b3d00("2", 1);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[(GetParentMenuType() == 6 || GetParentMenuType() == 0x19) ? 8 : 7]->FUN_004b3b10(0xa8, 0, 0);
		p_selected = g_unk0x554470->m_unk0x240 == 2;
		break;
	}
	case 8:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x7b, 0, 0);
		m_texts[0]->FUN_004b3b10(9, 0, 0);
		m_texts[1]->FUN_004b3b10(8, 0, 0);
		m_texts[2]->FUN_004b3b10(0x20c, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		break;
	case 9:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x7c, 0, 0);
		m_texts[0]->FUN_004b3b10(0xa9, 0, 0);
		m_texts[0]->FUN_004b3d00("1", 1);
		m_texts[1]->FUN_004b3b10(0xa9, 0, 0);
		m_texts[1]->FUN_004b3d00("2", 1);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		SetActivePlayers(3);
		break;
	case 10: {
		m_unk0x1b0 = sVec2(0.375f, 0.4f);
		rowGap = 0.12f;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x7a, 0, 0);
		m_texts[0]->FUN_004b3b10(0x32c, 0, 0);
		m_texts[1]->FUN_004b3b10(0x32d, 0, 0);
		m_texts[2]->FUN_004b3b10(0x33f, 0, 0);
		m_texts[3]->FUN_004b3b10(0x80, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		sVec2 at = m_unk0x1b0;
		at.m_x = FUN_00423540(titleScale, 1.0f) * 0.5f - 0.08f + at.m_x;
		at.m_y = at.m_y + titleGap + titleOffset + 0.06f;
		cSlider* slider = (cSlider*) FUN_00420c80(3);
		if (slider != 0) {
			slider->Begin(0, &at, (float) (gpGameData->m_unk0x20c - 1) * 0.11111111f, 0.11111111f, 0, 0x398,
				0x399, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) FUN_00420c80(3);
		if (slider != 0) {
			slider->Begin(1, &at, (float) (gpGameData->m_unk0x210 - 1) * 0.11111111f, 0.11111111f, 0, 0x20d,
				0x20f, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) FUN_00420c80(3);
		if (slider != 0) {
			slider->Begin(2, &at, (float) (gpGameData->m_unk0x214 - 1) * 0.25f, 0.25f, 0, 0x20d, 0x20f, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) FUN_00420c80(3);
		if (slider != 0) {
			static String24 s_modeNames[50];
			cSecondaryManager* flow = g_unk0x554470;
			int count = flow->m_unk0x4bc;
			if (count > 1) {
				int modeIndex;
				for (modeIndex = 0; modeIndex < count; modeIndex++) {
					sprintf(s_modeNames[modeIndex].m_name, "%d x %d x %d", flow->m_unk0x264[modeIndex].m_width,
						flow->m_unk0x264[modeIndex].m_height, flow->m_unk0x264[modeIndex].m_bpp);
				}
				int found;
				sDisplayMode cur;
				cur.m_width = gpDisplayChars->m_width;
				cur.m_height = gpDisplayChars->m_height;
				cur.m_bpp = gpDisplayChars->m_bpp;
				for (modeIndex = 0; modeIndex < count; modeIndex++) {
					sDisplayMode* entry = &flow->m_unk0x264[modeIndex];
					if (entry->m_width >= cur.m_width) {
						if (entry->m_width != cur.m_width) {
							break;
						}
						if (entry->m_height >= cur.m_height) {
							if (entry->m_height != cur.m_height) {
								break;
							}
							if (entry->m_bpp >= cur.m_bpp) {
								break;
							}
						}
					}
				}
				found = modeIndex;
				if (found >= count) {
					found = count - 1;
				}
				float step = 1.0f / (float) (count - 1);
				slider->Begin(3, &at, (float) found * step, step, s_modeNames, 0x20d, 0x20f, 0.3f);
			} else {
				m_texts[3]->FUN_004b3b10(-1, 0, 0);
			}
		}
		break;
	}
	case 0xb: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0x23d, 0, 0);
		int back;
		if (GetRootMenuType() != 0xb) {
			back = 0xb2;
		} else {
			back = 0xb7;
		}
		m_texts[8]->FUN_004b3b10(back, 0, 0);
		cStringSelect* list = (cStringSelect*) FUN_00420c80(9);
		if (list != 0) {
			const int* table = (GetApp()->VTable0x7c() != 0) ? LanguageTableNTSC : LanguageTablePAL;
			int n = (GetApp()->VTable0x7c() != 0) ? 1 : 8;
			int sel;
			int modeIndex;
			int ids[9];
			for (sel = 0; sel < n; sel++) {
				if (table[sel * 2] == gpGameData->m_language) {
					break;
				}
			}
			if (sel == n) {
				sel = 0;
			}
			for (modeIndex = 0; modeIndex < n; modeIndex++) {
				ids[modeIndex] = table[modeIndex * 2 + 1];
			}
			list->Begin(0, &sVec2(0.5f, 0.44f), ids, n, sel, 0, 1, 1.0f, -1.0f, 1);
		}
		break;
	}
	case 0xc: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(10, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cOnOff* toggle = (cOnOff*) FUN_00420c80(7);
		if (toggle != 0) {
			toggle->Begin(0, &sVec2(0.5f, 0.44f), gpGameData->m_unk0xa4, 1, 1);
		}
		break;
	}
	case 0xd: {
		m_unk0x1b0 = sVec2(0.5f, 0.44f);
		m_unk0x1dc = 1;
		m_texts[0]->FUN_004b3b10(9, 0, 0);
		m_texts[8]->FUN_004b3b10(0x1c, 0, 0);
		cDial* volume = (cDial*) FUN_00420c80(0);
		if (volume != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, &at, gpGameData->m_unk0x9c, 2, 0);
		}
		break;
	}
	case 0xe: {
		m_unk0x1b0 = sVec2(0.5f, 0.44f);
		m_unk0x1dc = 1;
		m_texts[0]->FUN_004b3b10(8, 0, 0);
		m_texts[8]->FUN_004b3b10(0x1c, 0, 0);
		cDial* volume = (cDial*) FUN_00420c80(0);
		if (volume != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, &at, gpGameData->m_musicVolume, 1, 0);
		}
		break;
	}
	case 0xf: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0x20c, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cStringSelect* list = (cStringSelect*) FUN_00420c80(9);
		if (list != 0) {
			int ids[3];
			ids[0] = 0x20d;
			ids[1] = 0x20e;
			ids[2] = 0x20f;
			list->Begin(0, &sVec2(0.5f, 0.44f), ids, 3, gpGameData->m_unk0xa0, 0, 1, 1.0f, -1.0f, 1);
		}
		break;
	}
	case 0x10:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0xaa, 0, 0);
		m_texts[0]->FUN_004b3b10(0x7d, 0, 0);
		m_texts[1]->FUN_004b3b10(0xab, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		break;
	case 0x11: {
		m_unk0x1e8 = 0;
		m_unk0x1b0 = sVec2(0.5f, 0.37f);
		m_texts[0]->FUN_004b3b10(0x7d, 0, 0);
		sPageMode* mode = (sPageMode*) FUN_00420c80(0xd);
		if (mode != 0) {
			sVec2 at = m_unk0x1b0;
			unsigned int player = ~(unsigned int) m_unk0x218 & 1;
			at.m_y = at.m_y - 0.11f;
			mode->Begin(0, &at, player, (char*) gpGameData + player * 0xac + 0xb4, (char*) gpGameData + 0x160 - player * 0xac, 1);
		}
		break;
	}
	case 0x12: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0xab, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cOnOff* toggle = (cOnOff*) FUN_00420c80(7);
		if (toggle != 0) {
			toggle->Begin(0, &sVec2(0.5f, 0.44f), gpGameData->m_unk0xa8[~(unsigned int) m_unk0x218 & 1], 1, 1);
		}
		break;
	}
	case 0x13:
		m_unk0x1ec = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x75, 0, 0);
		m_texts[0]->FUN_004b3b10(0x68, 0, 0);
		m_texts[1]->FUN_004b3b10(0x78, 0, 0);
		m_texts[2]->FUN_004b3b10(0x79, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x04 = 0;
		gpRaceData->m_unk0x00 = 1;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(3);
		break;
	case 0x14:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x77, 0, 0);
		m_texts[0]->FUN_004b3b10(0xb4, 0, 0);
		m_texts[1]->FUN_004b3b10(0xb3, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x00 = 2;
		gpRaceData->m_unk0x08 = -1;
		SetActivePlayers(1);
		FE_NET->NeitherServerNorClient();
		break;
	case 0x15:
		m_unk0x1ec = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0xb4, 0, 0);
		m_texts[0]->FUN_004b3b10(0x68, 0, 0);
		m_texts[1]->FUN_004b3b10(0x78, 0, 0);
		m_texts[2]->FUN_004b3b10(0x79, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		gpRaceData->m_unk0x00 = 2;
		gpRaceData->m_unk0x08 = -1;
		break;
	case 0x16:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0xf0, 0, 0);
		m_texts[0]->FUN_004b3b70("SESSION1", 0, 0);
		m_texts[1]->FUN_004b3b70("SESSION2", 0, 0);
		m_texts[2]->FUN_004b3b70("SESSION3", 0, 0);
		m_texts[3]->FUN_004b3b70("SESSION4", 0, 0);
		m_texts[4]->FUN_004b3b70("SESSION5", 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		SetUpNetworkSessionsMenu();
		FE_NET->StartClient();
		break;
	case 0x17: {
		m_unk0x1b0 = sVec2(0.8f, 0.78f);
		m_unk0x1e8 = 0;
		style = 0;
		m_texts[6]->FUN_004b3b10(0xf1, 0, 0);
		if (FE_NET->m_unk0x5c == 1) {
			m_texts[0]->FUN_004b3b10(0xf2, 0, 0);
			m_texts[1]->FUN_004b3b10(0xf3, 0, 0);
		}
		m_texts[2]->FUN_004b3b10(0xf4, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		cLobbyDetailsDisplay* page = (cLobbyDetailsDisplay*) FUN_00420c80(0xe);
		if (page != 0) {
			page->Begin(-1, &sVec2(0.68f, 0.07f), 0);
			page->m_unk0x1c = 1;
			page->m_unk0x20 = 1;
			page->m_unk0x24 = 1;
		}
		page = (cLobbyDetailsDisplay*) FUN_00420c80(0xe);
		if (page != 0) {
			page->Begin(-1, &sVec2(0.07f, 0.84f), 1);
			page->m_unk0x1c = 1;
			page->m_unk0x24 = 1;
		}
		page = (cLobbyDetailsDisplay*) FUN_00420c80(0xe);
		if (page != 0) {
			page->Begin(-1, &sVec2(0.07f, 0.22f), 2);
			page->m_unk0x1c = 1;
			page->m_unk0x24 = 1;
		}
		break;
	}
	case 0x18:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[6]->FUN_004b3b10(0x11, 0, 0);
		m_texts[0]->FUN_004b3b10(0xa9, 0, 0);
		m_texts[0]->FUN_004b3d00("1", 1);
		m_texts[1]->FUN_004b3b10(0xa9, 0, 0);
		m_texts[1]->FUN_004b3d00("2", 1);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		SetActivePlayers(3);
		break;
	case 0x19:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->FUN_004b3b10(0x67, 0, 0);
		m_texts[0]->FUN_004b3b10(0xac, 0, 0);
		m_texts[1]->FUN_004b3b10(0x340, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		if (*(int*) &g_unk0x554484->m_backup != 1) {
			m_unk0x1f0[1] = 1;
		}
		break;
	case 0x1a: {
		m_unk0x1b0 = sVec2(0.32f, 0.5f);
		m_unk0x1dc = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x78, 0, 0);
		m_texts[0]->FUN_004b3b10(0xf2, 0, 0);
		m_texts[1]->FUN_004b3b10(0x11a, 0, 0);
		m_texts[2]->FUN_004b3b10(0x11b, 0, 0);
		m_texts[3]->FUN_004b3b10(0x72, 0, 0);
		m_texts[4]->FUN_004b3b10(0x11c, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		if (gpRaceData->m_unk0x1a6c == 0) {
			m_unk0x1f0[0] = 1;
			m_unk0x1f0[2] = 1;
			m_unk0x1f0[3] = 1;
			p_selected = 1;
		} else if (gpRaceData->m_unk0x1a6c >= 10) {
			m_unk0x1f0[1] = 1;
			m_unk0x1f0[4] = 1;
			p_selected = 0;
		}
		cLeagueTracks* page = (cLeagueTracks*) FUN_00420c80(0x11);
		if (page != 0) {
			page->Begin(-1, &sVec2(0.73f, 0.35f), 1);
			page->m_unk0x24 = 1;
		}
		break;
	}
	case 0x1b: {
		m_unk0x1ec = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0x6b, 0, 0);
		m_texts[0]->FUN_004b3b10(0x84, 0, 0);
		m_texts[1]->FUN_004b3b10(0x86, 0, 0);
		m_texts[2]->FUN_004b3b10(0x87, 0, 0);
		m_texts[3]->FUN_004b3b10(0x85, 0, 0);
		m_texts[4]->FUN_004b3b10(0x88, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		for (i = 0; i < 5; i++) {
			if (gpGameData->m_unlocks.IsControllerActive(i) == 0) {
				int slot;
				switch (i) {
				case 1:
					slot = 3;
					break;
				case 2:
					slot = 1;
					break;
				case 3:
					slot = 2;
					break;
				default:
					slot = i;
					break;
				}
				m_unk0x1f0[slot] = 1;
			}
		}
		unsigned int choice;
		switch (gpGameData->m_unk0x7f9c) {
		case 1:
			choice = 3;
			break;
		case 2:
			choice = 1;
			break;
		case 3:
			choice = 2;
			break;
		case 4:
			choice = 4;
			break;
		default:
			choice = 0;
			break;
		}
		if (m_unk0x1f0[choice] == 0) {
			p_selected = choice;
		}
		break;
	}
	case 0x1c: {
		m_unk0x1b0 = sVec2(0.42f, 0.5f);
		m_unk0x1dc = 1;
		int car = gpRaceData->m_unk0x0c;
		if (gpRaceData->m_unk0x08 == 2) {
			car = gpRaceData->m_kind[gpRaceData->m_unk0x1a70[0]];
		}
		int count = 5;
		int base;
		switch (car) {
		case 1:
			base = 0x8d;
			break;
		case 2:
			base = 0x97;
			break;
		case 3:
			base = 0x9c;
			break;
		case 4:
			base = 0xa1;
			break;
		default:
			base = 0x92;
			count = 4;
			break;
		}
		int title = 0x6c;
		if (gpRaceData->m_unk0x08 == -1) {
			title = 0x69;
		}
		style = 0;
		m_texts[6]->FUN_004b3b10(title, 0, 0);
		for (i = 0; i < count; i++) {
			m_texts[i]->FUN_004b3b10(base + i, 0, 0);
		}
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		for (i = 0; i < count; i++) {
			if (gpGameData->m_unlocks.IsTrackUnlocked(car, i + 1) == 0) {
				m_unk0x1f0[i] = 1;
			}
		}
		int chosen = gpGameData->m_unk0x7fa0[car] - 1;
		if (m_unk0x1f0[chosen] == 0) {
			p_selected = chosen;
		}
		break;
	}
	case 0x1d: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0xb, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cNumberSelect* number = (cNumberSelect*) FUN_00420c80(8);
		if (number != 0) {
			int car;
			int level;
			sGameState* state = gpRaceData;
			if (state->m_unk0x08 == 2) {
				car = state->m_kind[state->m_unk0x1a70[0]];
				level = state->m_item[state->m_unk0x1a70[0]];
			} else {
				car = state->m_unk0x0c;
				level = state->m_unk0x10;
			}
			int laps = ((int*) gpGameData)[level + (car + 2) * 5];
			number->Begin(0, &sVec2(0.5f, 0.44f), laps, 1, 5, 1);
		}
		break;
	}
	case 0x1e:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_unk0x1dc = 1;
		style = 0;
		m_texts[6]->FUN_004b3b10(0xb0, 0, 0);
		m_texts[0]->FUN_004b3b10(0xad, 0, 0);
		m_texts[1]->FUN_004b3b10(0xae, 0, 0);
		m_texts[5]->FUN_004b3b10(6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xa8, 0, 0);
		for (i = 0; i < 2; i++) {
			if (gpGameData->m_unlocks.IsBonusUnlocked(gpRaceData->m_unk0x0c, i) == 0) {
				m_unk0x1f0[i] = 1;
			}
		}
		break;
	case 0x1f: {
		m_unk0x1e8 = 0;
		m_unk0x1b0 = sVec2(0.5f, 0.36f);
		m_texts[0]->FUN_004b3b10(0xb6, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb1, 0, 0);
		sPageFlag* flag = (sPageFlag*) FUN_00420c80(0xc);
		if (flag != 0) {
			flag->Begin(0, &sVec2(0.5f, 0.25f),
				(const wchar_t*) ((char*) gpGameData + (~(unsigned int) m_unk0x218 & 1) * 0x14 + 4), 1);
		}
		break;
	}
	case 0x20: {
		m_unk0x1b0 = sVec2(0.5f, 0.36f);
		m_texts[0]->FUN_004b3b10(0x6e, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cMiniFigSelect* choice = (cMiniFigSelect*) FUN_00420c80(10);
		if (choice != 0) {
			choice->Begin(0, (sHudVec2*) &sVec2(0.5f, 0.3f), 1.0f, 0, 1, 1);
			choice->m_unk0x1c = 1;
			int* db = (int*) g_unk0x554494;
			int windowStart0 = db[0x458 / 4] - 8;
			int windowStart1 = db[0x470 / 4] - 8;
			int windowStart2 = db[0x460 / 4] - 8;
			int windowStart3 = db[0x468 / 4] - 8;
			for (int j = 0; j < 8; j++) {
				rec[0] = windowStart0 + j;
				rec[1] = windowStart1 + j;
				rec[2] = windowStart2 + j;
				rec[3] = windowStart3 + j;
				choice->AddMiniFig((sHudIconEntry*) rec);
			}
			for (int off = 0; off < 0x20; off += 0x10) {
				choice->AddMiniFig((sHudIconEntry*) ((char*) gpGameData + 0x7f6c + off));
			}
			choice->FUN_0042c6b0(gpGameData->m_unk0x7f8c[~m_unk0x218 & 1]);
		}
		break;
	}
	case 0x21: {
		m_unk0x1b0 = sVec2(0.5f, 0.36f);
		m_texts[0]->FUN_004b3b10(0x6d, 0, 0);
		m_texts[8]->FUN_004b3b10(0xb2, 0, 0);
		cCarSelect* blob = (cCarSelect*) FUN_00420c80(0xb);
		if (blob != 0) {
			int first = 0;
			int total = 0;
			int withExtras = 1;
			int ids[5];
			int counts[5];
			ids[1] = 0;
			ids[2] = 0;
			ids[3] = 0;
			ids[4] = 0;
			counts[1] = 0;
			counts[2] = 0;
			counts[3] = 0;
			counts[4] = 0;
			if (gpRaceData->m_unk0x08 == 4 && gpRaceData->m_unk0x0c == 0) {
				ids[0] = 0x2d;
				counts[0] = 1;
				withExtras = 0;
				first = 1;
			} else {
				ids[0] = g_unk0x53ee48[0];
				counts[0] = g_unk0x53ee34[0];
				ids[1] = g_unk0x53ee48[2];
				counts[1] = g_unk0x53ee34[2];
				ids[2] = g_unk0x53ee48[3];
				counts[2] = g_unk0x53ee34[3];
				ids[3] = g_unk0x53ee48[1];
				counts[3] = g_unk0x53ee34[1];
				ids[4] = g_unk0x53ee48[4];
				counts[4] = g_unk0x53ee34[4];
			}
			blob->Begin(0, (sHudVec2*) &sVec2(0.5f, 0.3f), 1.0f, first, 1, 1);
			blob->m_unk0x1c = 1;
			for (i = 0; i < 5; i++) {
				int* model = (int*) ((char*) g_unk0x554470 + 0x180) + ids[i];
				int n = counts[i];
				if (n > 0) {
					total += n;
					do {
						blob->AddCar((sHudModel*) *model);
						model++;
						n--;
					} while (n != 0);
				}
			}
			if (withExtras != 0) {
				char* rec = (char*) gpGameData + 0x94c;
				total += 0x28;
				for (int n = 0x28; n != 0; n--) {
					blob->AddCar((sHudModel*) rec);
					rec += 0x2f4;
				}
				cCarLockData* flags = &gpGameData->m_trackFlags;
				int* table = (int*) ((char*) g_unk0x554470 + 0x180);
				for (i = 0; i < g_unk0x53ee64[0]; i++) {
					int id = g_unk0x53ee5c[i];
					if (flags->IsCarUnlocked(id) != 0) {
						blob->AddCar((sHudModel*) table[id]);
						total++;
					}
				}
			}
			int sel = gpGameData->m_unk0x7f94[~m_unk0x218 & 1];
			if (sel >= total) {
				sel = 0;
			}
			blob->SetCurrCar(sel);
		}
		break;
	}
	case 0x22: {
		m_unk0x1b0 = sVec2(0.4f, 0.36f);
		if (gpRaceData->m_unk0x00 != 2 || FE_NET->m_unk0x5c != 2) {
			m_unk0x1dc = 1;
		}
		unsigned int who = ~m_unk0x218 & 1;
		m_texts[0]->FUN_004b3980((const wchar_t*) ((char*) gpGameData + who * 0x14 + 4), 0, 0);
		m_texts[8]->FUN_004b3b10(0xb7, 0, 0);
		sFePlayerRec* player = &FE_PLAYERS(gpRaceData)[who];
		cMiniFigSelect* choice = (cMiniFigSelect*) FUN_00420c80(10);
		if (choice != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_x = at.m_x + 0.125f;
			at.m_y = at.m_y + 0.09f;
			choice->Begin(-1, (sHudVec2*) &at, 0.5f, 1, 0, 1);
			choice->AddMiniFig((sHudIconEntry*) &player->m_unk0x324);
			choice->FUN_0042c6b0(0);
			choice->m_unk0x1c = 1;
		}
		cCarSelect* blob = (cCarSelect*) FUN_00420c80(0xb);
		if (blob != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_x = at.m_x - 0.1f;
			at.m_y = at.m_y - 0.06f;
			blob->Begin(-1, (sHudVec2*) &at, 0.5f, 1, 1, 1);
			blob->AddCar((sHudModel*) player->m_unk0x20);
			blob->SetCurrCar(0);
			blob->m_unk0x1c = 1;
		}
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at(0.5f, m_unk0x1b0.m_y + 0.44f);
			ch->Begin(0, &at, 1, -1, -1, 0xb8, -1, 0.8f, 0, 1);
			ch->m_unk0x1c = 1;
			ch->m_unk0x24 = 1;
		}
		break;
	}
	case 0x23: {
		style = 1;
		m_texts[6]->FUN_004b3b10(0x16, 0, 0);
		m_texts[0]->FUN_004b3b10(0x17, 0, 0);
		m_texts[1]->FUN_004b3b10(0x18, 0, 0);
		m_texts[2]->FUN_004b3b10(8, 0, 0);
		m_texts[3]->FUN_004b3b10(9, 0, 0);
		if (gpRaceData->m_unk0x04 != 0 && gpRaceData->m_unk0x08 == 7) {
			m_texts[4]->FUN_004b3b10(0x19, 0, 0);
		}
		int id = 0x239;
		if (gpRaceData->m_unk0x08 == 3) {
			id = 0x33c;
		} else if (gpRaceData->m_unk0x08 == 4) {
			id = 0x33b;
		} else if (gpRaceData->m_unk0x08 == 2) {
			id = 0x3a3;
		}
		m_texts[5]->FUN_004b3b10(id, 0, 0);
		break;
	}
	case 0x24: {
		style = 1;
		m_texts[6]->FUN_004b3b10(0x16, 0, 0);
		m_texts[0]->FUN_004b3b10(0x17, 0, 0);
		m_texts[1]->FUN_004b3b10(8, 0, 0);
		m_texts[2]->FUN_004b3b10(9, 0, 0);
		m_texts[3]->FUN_004b3b10(0x19, 0, 0);
		int id;
		if (*(int*) ((char*) g_unk0x55447c + 0xe4) != 0) {
			id = 0x247;
		} else {
			id = 0x23a;
		}
		m_texts[5]->FUN_004b3b10(id, 0, 0);
		break;
	}
	case 0x25: {
		style = 1;
		m_texts[6]->FUN_004b3b10(0x16, 0, 0);
		m_texts[0]->FUN_004b3b10(0x18, 0, 0);
		m_texts[7]->FUN_004b3b10(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset + 0.04f;
			ch->Begin(0, &at, 0, -1, -1, 0x1b, -1, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case 0x26: {
		style = 1;
		m_texts[6]->FUN_004b3b10(0x16, 0, 0);
		m_texts[0]->FUN_004b3b10(8, 0, 0);
		m_texts[7]->FUN_004b3b10(0x1c, 0, 0);
		cDial* volume = (cDial*) FUN_00420c80(0);
		if (volume != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, &at, gpGameData->m_musicVolume, 1, 0);
			sPoint2 lo = volume->m_boundsMin;
			sPoint2 hi = volume->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.03f;
		}
		break;
	}
	case 0x27: {
		style = 1;
		m_texts[6]->FUN_004b3b10(0x16, 0, 0);
		m_texts[0]->FUN_004b3b10(9, 0, 0);
		m_texts[7]->FUN_004b3b10(0x1c, 0, 0);
		cDial* volume = (cDial*) FUN_00420c80(0);
		if (volume != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, &at, gpGameData->m_unk0x9c, 2, 0);
			sPoint2 lo = volume->m_boundsMin;
			sPoint2 hi = volume->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.03f;
		}
		break;
	}
	case 0x28: {
		int id = 0x239;
		if (g_unk0x679fe0 != 0) {
			style = 1;
			m_texts[6]->FUN_004b3b10(0x16, 0, 0);
			switch (gpRaceData->m_unk0x08) {
			case 7:
				id = *(int*) ((char*) g_unk0x55447c + 0xe4) != 0 ? 0x247 : 0x23a;
				break;
			case 3:
				id = 0x33c;
				break;
			case 4:
				id = 0x33b;
				break;
			case 2:
				id = 0x3a3;
				break;
			}
		} else if (gpRaceData->m_unk0x04 != 0) {
			id = 0x23a;
		}
		m_texts[0]->FUN_004b3b10(id, 0, 0);
		m_texts[7]->FUN_004b3b10(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset + 0.04f;
			int entry;
			int noEntry;
			if (id == 0x23a) {
				entry = 0x348;
				noEntry = 0x1b;
			} else {
				entry = 0x1b;
				noEntry = -1;
			}
			ch->Begin(0, &at, 0, -1, -1, entry, noEntry, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case 0x2a: {
		if (GetRootMenuType() == 0x2d) {
			m_unk0x1b0 = *(sVec2*) &g_unk0x561720;
		} else {
			m_unk0x1b0 = sVec2(0.5f, 0.45f);
		}
		int id;
		if (m_unk0x204 == 2) {
			id = 0x340;
		} else {
			id = m_unk0x204 != 1 ? 0x19 : 0x83;
		}
		m_texts[0]->FUN_004b3b10(id, 0, 0);
		int row;
		if (g_unk0x554450 != 0) {
			row = 7;
		} else {
			row = 8;
		}
		m_texts[row]->FUN_004b3b10(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset + 0.06f;
			ch->Begin(0, &at, 0, -1, -1, 0x1b, -1, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case 0x2b: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0x83, 0, 0);
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + titleGap + titleOffset + 0.08f;
			ch->Begin(0, &at, 0, -1, -1, -1, -1, 0.8f, 0, 1);
		}
		break;
	}
	case 0x29: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 1;
		int title = 99;
		if (gpRaceData->m_unk0x08 == 4) {
			title = 0x39a;
		} else if (gpRaceData->m_unk0x08 == 3) {
			title = 0x39b;
		}
		m_texts[6]->FUN_004b3b10(title, 0, 0);
		if (gpRaceData->m_unk0x04 != 0) {
			m_texts[0]->FUN_004b3b10(0x14c, 0, 0);
			if (gpRaceData->m_unk0x0c != 0) {
				m_texts[3]->FUN_004b3b10(0x23b, 0, 0);
			}
		}
		if (gpRaceData->m_unk0x08 == 2) {
			if (gpRaceData->m_unk0x1a70[0] < gpRaceData->m_unk0x1a6c) {
				m_texts[0]->FUN_004b3b10(0x13f, 0, 0);
			}
			cPostRaceInfo* page = (cPostRaceInfo*) FUN_00420c80(2);
			if (page != 0) {
				sVec2 at = m_unk0x1b0;
				at.m_y = rowGap * 3.0f + at.m_y + titleGap + titleOffset + 0.1f;
				page->Begin(-1, &at);
				page->m_unk0x1c = 1;
				page->m_unk0x24 = 1;
			}
		} else {
			// cmp 2 / jne, then a sub 3 / je / dec chain whose three arms are identical (orig 0x420643).
			switch (gpRaceData->m_unk0x08) {
			case 3:
				m_texts[1]->FUN_004b3b10(0x238, 0, 0);
				break;
			case 4:
				m_texts[1]->FUN_004b3b10(0x238, 0, 0);
				break;
			default:
				m_texts[1]->FUN_004b3b10(0x238, 0, 0);
				break;
			}
		}
		if (gpRaceData->m_unk0x08 != 3 && gpRaceData->m_unk0x08 != 4 && gpRaceData->m_unk0x00 != 2 &&
			gpControlInterface->ReplayAllowed() != 0) {
			m_texts[2]->FUN_004b3b10(0x62, 0, 0);
		}
		int id = 7;
		if (gpRaceData->m_unk0x04 != 0) {
			id = 0x23a;
		} else if (gpRaceData->m_unk0x08 == 4) {
			id = 0x33b;
		}
		m_texts[5]->FUN_004b3b10(id, 0, 0);
		break;
	}
	case 0x2d:
		m_unk0x1b0 = *(sVec2*) &g_unk0x561720;
		m_texts[0]->FUN_004b3b10(0x17, 0, 0);
		m_texts[1]->FUN_004b3b10(0x19, 0, 0);
		m_texts[2]->FUN_004b3b10(0x23b, 0, 0);
		break;
	case 0x2e: {
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		m_texts[0]->FUN_004b3b10(0x19, 0, 0);
		cYesNo* ch = (cYesNo*) FUN_00420c80(1);
		if (ch != 0) {
			sVec2 at = m_unk0x1b0;
			at.m_y = at.m_y + titleGap + titleOffset + 0.06f;
			ch->Begin(0, &at, 0, -1, -1, -1, -1, 0.8f, 0, 1);
		}
		break;
	}
	case 0x2f:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 1;
		m_texts[6]->FUN_004b3b10(0x14e, 0, 0);
		m_texts[0]->FUN_004b3b10(0x86, 0, 0);
		m_texts[1]->FUN_004b3b10(0x87, 0, 0);
		m_texts[2]->FUN_004b3b10(0x85, 0, 0);
		m_texts[3]->FUN_004b3b10(0x88, 0, 0);
		break;
	case 0x30:
		m_unk0x1b0 = sVec2(0.5f, 0.5f);
		style = 1;
		m_texts[6]->FUN_004b3b10(0x1da, 0, 0);
		m_texts[0]->FUN_004b3b10(0x1db, 0, 0);
		m_texts[1]->FUN_004b3b10(0x1dc, 0, 0);
		m_texts[2]->FUN_004b3b10(0x1dd, 0, 0);
		break;
	}
	FindNumMenuOptions();
	for (i = 0; i < 5; i++) {
		if (m_unk0x1f0[i] != 0) {
			m_texts[i]->SetColour(&GreyedOutColour.m_value);
		} else {
			unsigned int white = 0xffffffff;
			m_texts[i]->SetColour(&white);
		}
	}
	int sel;
	if (m_numTexts != 0) {
		sel = p_selected;
		int ok = IsOptionValid(p_selected);
		while (ok == 0) {
			sel++;
			if (sel > 5) {
				sel = 0;
			}
			if (sel == p_selected) {
				break;
			}
			ok = IsOptionValid(sel);
		}
	} else {
		sel = p_selected;
	}
	Selected(m_depth) = sel;
	HighlightItem(Selected(m_depth), 1);
	sVec2 pos = m_unk0x1b0;
	pos.m_y = pos.m_y + titleOffset;
	m_texts[6]->SetScale(titleScale);
	m_texts[6]->SetPosition(&pos, 1);
	if (style >= 0) {
		m_texts[6]->SetColour(&g_unk0x561748.m_v[style]);
	}
	pos.m_y = pos.m_y + titleGap;
	for (i = 0; i < 5; i++) {
		if (m_texts[i]->m_text[0] != 0) {
			m_texts[i]->SetPosition(&pos, 1);
			pos.m_y = pos.m_y + rowGap;
		}
	}
	m_texts[5]->SetPosition(&pos, 1);
	pos.m_y = pos.m_y + tail;
	m_texts[7]->SetScale(hintScale);
	m_texts[7]->SetPosition(&pos, 1);
	m_texts[8]->SetScale(helpScale);
	m_texts[8]->SetPosition(&helpPos, 1);
	FindMenuBounds();
	UpdateMenuTab(1);
}

// FUNCTION: LEGORACERS2 0x420bd0
void cMenuManager::FUN_00420bd0()
{
}

// FUNCTION: LEGORACERS2 0x420be0
void cMenuManager::RemoveMenu(int p_flag)
{
	if (p_flag) {
		SaveMenuData();
	} else {
		int screen = m_screen;
		if (screen == 0xd || screen == 0xe || screen == 0x27 || screen == 0x26) {
			g_unk0x554470->SetSoundSettings();
		}
	}

	int i;
	for (i = 0; i < 14; i++) {
		HighlightItem(i, 0);
	}
	for (i = 0; i < 14; i++) {
		m_texts[i]->FUN_004b3b10(-1, 0, 0);
	}
	if (m_sprite) {
		m_sprite->SetVisibility(0);
	}
	for (i = 0; i < 18; i++) {
		if (pMenuItems[i]) {
			pMenuItems[i]->End();
		}
	}
}

// FUNCTION: LEGORACERS2 0x420c80
cMenuItem* cMenuManager::FUN_00420c80(int p_screen)
{
	int count;
	switch (p_screen) {
	case 3:
		count = 4;
		break;
	case 14:
		count = 3;
		break;
	// original: one case per screen. The direct jump table proves it: VC6 builds the two-level byte table when
	// 4 x (case ranges) + ~13 <= 3 x (table size); 18 entries need >= 11 ranges (fxr1, notes/workers/fxr1.md).
	case 0:
		count = 1;
		break;
	case 1:
		count = 1;
		break;
	case 2:
		count = 1;
		break;
	case 7:
		count = 1;
		break;
	case 8:
		count = 1;
		break;
	case 9:
		count = 1;
		break;
	case 10:
		count = 1;
		break;
	case 11:
		count = 1;
		break;
	case 12:
		count = 1;
		break;
	case 13:
		count = 1;
		break;
	case 17:
		count = 1;
		break;
	default:
		return 0;
	}

	int last = count - 1 + p_screen;
	int i;
	for (i = p_screen; i <= last; i++) {
		if (pMenuItems[i]->m_active == 0) {
			break;
		}
	}
	if (i > last) {
		return 0;
	}
	return pMenuItems[i];
}

// A text colour built in the argument list (each call site has its own 4-byte temporary in the original).
struct sFeColourArg {
	sFeColourArg(unsigned int p_value) : m_value(p_value) {}
	unsigned int m_value;
};

// A cleared input record built in the argument list.
struct sFeInputClear : public sEdgeControlData {
	sFeInputClear()
	{
		EdgeAxesBits = 0;
		AxesBits = 0;
		m_pressed = 0;
		m_buttons = 0;
	}
};

// The 0x2f4-byte profile block of a player slot, copied as a whole.
struct sFeProfileCopy {
	int m_unk0x00[0x2f4 / 4];
};

// The "accept" action of the front-end menus: switches on the current screen and the selected item.
// Returns 1 when something happened (the menus then swallow the click).
// FUNCTION: LEGORACERS2 0x420d30
int cMenuManager::SelectMenuItem()
{
	if (m_depth == 0) {
		return 0;
	}
	int result = 1;
	// 0x406cd0 is the folded `return 1`; the original calls it as the attract mode's own method (cDemoManager, attractmode.cpp).
	cDemoManager* demos = (cDemoManager*) g_unk0x554470->m_unk0x78;
	int item = Selected(m_depth);
	sFeNetState* net;
	sPlayerName buf;
	switch (Level(m_depth).m_screen) {
	case 0:
		switch (item) {
		case 0:
			break;
		case 1:
			break;
		case 2:
			break;
		case 3:
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 1:
		switch (item) {
		case 0:
			if (demos->StateMenu(1) != 0) {
				PushMenu(tMenuOnePlayer, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 1:
			if (demos->StateMenu(3) != 0) {
				PushMenu(tMenuSplitScreen, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 2:
			PushMenu(tMenuChooseP1OrP2, tMenuControlSameAsParent, 0);
			break;
		case 3:
			PushMenu(tMenuGameOptions, tMenuControlSameAsParent, 0);
			break;
		case 4:
			PushMenu(tMenuLoadSave, tMenuControlSameAsParent, 0);
			break;
		case 5:
			m_unk0x214 = 0;
			StartYesNoSubMenu((int) &sVec2(0.5f, 0.5f), 0, -1, -1, 0x348, 0x1b);
			break;
		default:
			result = 0;
			break;
		}
		g_unk0x5544c0->Sleep();
		break;
	case 2:
		switch (item) {
		case 0:
			gpRaceData->m_unk0x04 = 1;
			PushMenu(tMenuAdventure, tMenuControlSameAsParent, 0);
			break;
		case 1:
			gpRaceData->m_unk0x08 = 0;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 2:
			gpRaceData->m_unk0x08 = -1;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 3:
			gpRaceData->m_unk0x08 = 5;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 4:
			gpRaceData->m_unk0x08 = 4;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 3:
		switch (item) {
		case 0:
			PushMenu(tMenuSplitScreen, tMenuControlSameAsParent, 0);
			break;
		case 1:
			PushMenu(tMenuNetwork, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 4:
		switch (item) {
		case 0:
			FinishMenu(0);
			m_unk0x1d8 = 2;
			break;
		case 1:
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 5:
		switch (item) {
		case 0:
			PushMenu(tMenuSound, tMenuControlSameAsParent, 0);
			break;
		case 1:
			PushMenu(tMenuControls, tMenuControlSameAsParent, 0);
			break;
		case 2:
			PushMenu(tMenuGraphics, tMenuControlSameAsParent, 0);
			break;
		case 3:
			PushMenu(tMenuLanguage, tMenuControlSameAsParent, 0);
			break;
		case 4:
			PushMenu(tMenuCatchUp, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 6:
		switch (item) {
		case 0:
			m_unk0x204 = 1;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 1:
			m_unk0x204 = 3;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 7:
		switch (item) {
		case 0:
		case 1:
			g_unk0x554470->SetScreenResolution(item + 1);
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 8:
		switch (item) {
		case 0:
			PushMenu(tMenuSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case 1:
			PushMenu(tMenuMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case 2:
			PushMenu(tMenuSoundQuality, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 9:
		switch (item) {
		case 0:
		case 1:
			if (demos->StateMenu(item + 1) != 0) {
				m_unk0x21c = item + 1;
				PushMenu(tMenuChooseButtons, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 10:
		switch (item) {
		case 0:
		case 1:
		case 2:
		case 3:
			result = 0;
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0xb:
		if (item == 0) {
			if (GetRootMenuType() == 0xb) {
				StartNewRootMenu(tMenuMainMenu);
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case 0x10:
		switch (item) {
		case 0:
			PushMenu(tMenuChooseButtons, tMenuControlSameAsParent, 0);
			break;
		case 1:
			PushMenu(tMenuVibration, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x11:
		if (item == 0
			&& GetControllerConfigMapping(0, (int) ((char*) gpGameData + (~(unsigned int) m_unk0x218 & 1) * 0xac + 0xb4)) != 0) {
			PopMenu(1, 1);
		} else {
			result = 0;
		}
		break;
	case 0x13:
		switch (item) {
		case 3:
			gpRaceData->m_unk0x04 = 1;
			PushMenu(tMenuAdventure, tMenuControlSameAsParent, 0);
			break;
		case 0:
			gpRaceData->m_unk0x08 = 0;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 1:
			if (demos->StateMenu(1) != 0) {
				gpRaceData->m_unk0x08 = 2;
				m_unk0x21c = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
				gpRaceData->m_unk0x1a6c = 0;
				gpRaceData->m_unk0x1a70[0] = 0;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 4:
			gpRaceData->m_unk0x08 = 4;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 2:
			gpRaceData->m_unk0x08 = 3;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x14:
		switch (item) {
		case 0:
			PushMenu(tMenuHost, tMenuControlSameAsParent, 0);
			net = FE_NET;
			net->m_unk0x5c = 1;
			net->m_unk0x60 = 0;
			break;
		case 1:
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			net = FE_NET;
			net->m_unk0x5c = 2;
			net->m_unk0x64 = 0;
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x15:
		switch (item) {
		case 0:
			gpRaceData->m_unk0x08 = 0;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 1:
			gpRaceData->m_unk0x08 = 2;
			m_unk0x21c = 1;
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			break;
		case 2:
			gpRaceData->m_unk0x08 = 3;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x16:
		switch (item) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
			if (FE_NET->ConnectToServer(item) != 0) {
				PushMenu(tMenuLobby, tMenuControlSameAsParent, 0);
			}
			break;
		case 5:
			FE_NET->SendPingResponse();
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x18:
		switch (item) {
		case 0:
		case 1:
			if (demos->StateMenu(item + 1) != 0) {
				m_unk0x21c = item + 1;
				PushMenu(tMenuBuilder, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x17:
		if ((FE_NET->m_unk0x60 == 2 || FE_NET->m_unk0x64 == 4) && FE_NET->m_unk0x2a84 != 0) {
			break;
		}
		switch (item) {
		case 0:
			FE_NET->ServerStartingPreRace();
			break;
		case 1: {
			int off = ((sFeObj549fbc*) gpNetworkManager)->VTable0x40() == 0;
			((sFeObj549fbc*) gpNetworkManager)->VTable0x3c(off);
			if (off != 0) {
				m_texts[1]->FUN_004b3b10(0xf3, 0x41, 0);
			} else {
				m_texts[1]->FUN_004b3b10(0x10b, 0x41, 0);
			}
			break;
		}
		case 2:
			FE_NET->m_unk0x2a84 = 1;
			SetControlsActive(0);
			break;
		case 5:
			if (FE_NET->m_unk0x5c == 1) {
				FE_NET->StartTheRace();
			} else {
				FE_NET->SendPingResponse();
			}
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x19:
		switch (item) {
		case 0:
			g_unk0x554484->ResetStoryData();
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			break;
		case 1:
			m_unk0x214 = 1;
			StartYesNoSubMenu((int) &sVec2(0.5f, 0.55f), 0, -1, -1, 0x1b, -1);
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x1a:
		switch (item) {
		case 0:
			if (demos->StateMenu(3) != 0) {
				m_unk0x214 = 2;
				StartYesNoSubMenu((int) &sVec2(0.5f, 0.5f), 1, -1, -1, 0x1b, -1);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 1:
			if (gpRaceData->m_unk0x1a6c < 10) {
				gpRaceData->m_unk0x1a70[0] = gpRaceData->m_unk0x1a6c;
				PushMenu(tMenuChooseWorld, tMenuControlSecondaries, 0);
			}
			break;
		case 2:
			if (gpRaceData->m_unk0x1a6c > 0) {
				cLeagueTracks* list = (cLeagueTracks*) pMenuItems[17];
				if ((m_unk0x1e0 & 1) != 0) {
					int slot = list->m_selected;
					gpRaceData->m_unk0x1a6c = gpRaceData->m_unk0x1a6c - 1;
					while (slot < gpRaceData->m_unk0x1a6c) {
						gpRaceData->m_kind[slot] = gpRaceData->m_kind[slot + 1];
						gpRaceData->m_item[slot] = gpRaceData->m_item[slot + 1];
						gpRaceData->m_value[slot] = gpRaceData->m_value[slot + 1];
						slot++;
					}
					int changed;
					((cLeagueTracks*) pMenuItems[17])->Update(&changed, &sFeInputClear());
				} else {
					list->SetControlsActive(1);
					SetControlsActive(0);
				}
			}
			if (gpRaceData->m_unk0x1a6c == 0) {
				Selected(m_depth) = 1;
				HighlightItem(2, 0);
				HighlightItem(1, 1);
				m_unk0x1f0[0] = 1;
				m_texts[0]->SetColour(&GreyedOutColour.m_value);
				m_unk0x1f0[2] = 1;
				m_texts[2]->SetColour(&GreyedOutColour.m_value);
				m_unk0x1f0[3] = 1;
				m_texts[3]->SetColour(&GreyedOutColour.m_value);
			} else {
				m_unk0x1f0[1] = 0;
				m_texts[1]->SetColour((unsigned int*) &sFeColourArg(0xffffffff));
				m_unk0x1f0[4] = 0;
				m_texts[4]->SetColour((unsigned int*) &sFeColourArg(0xffffffff));
			}
			break;
		case 3:
			if (gpRaceData->m_unk0x1a6c > 0) {
				cLeagueTracks* list = (cLeagueTracks*) pMenuItems[17];
				if ((m_unk0x1e0 & 1) != 0) {
					gpRaceData->m_unk0x1a70[0] = list->m_selected;
					PushMenu(tMenuChooseWorld, tMenuControlSecondaries, 0);
				} else {
					list->SetControlsActive(1);
					SetControlsActive(0);
				}
				break;
			}
			// falls through (as in the original)
		case 4:
			if (gpRaceData->m_unk0x1a6c < 10) {
				int roll[2] = {0, 0};
				int devices[5] = {0, 0, 0, 0, 0};
				int i;
				for (i = 0; i < 2; i++) {
					int n = 0;
					if (i == 0) {
						int found = 0;
						int* out = devices;
						for (n = 0; n < 5; n++) {
							if (gpGameData->m_unlocks.IsControllerActive(n) != 0) {
								*out = n;
								found++;
								out++;
							}
						}
						n = found;
					} else {
						n = (roll[0] != 0) + 4;
					}
					cRandomInt* rng = &GetRandomWrapper()->m_int1;
					rng->m_seed = rng->m_seed * rng->m_mul + rng->m_add;
					roll[i] = ((int) ((((int) rng->m_seed >> 8) & 0xffffff) * n)) >> 24;
				}
				gpRaceData->m_kind[gpRaceData->m_unk0x1a6c] = devices[roll[0]];
				gpRaceData->m_item[gpRaceData->m_unk0x1a6c] = roll[1] + 1;
				gpRaceData->m_value[gpRaceData->m_unk0x1a6c] =
					g_unk0x53ee64[gpRaceData->m_kind[gpRaceData->m_unk0x1a6c] * 5 + gpRaceData->m_item[gpRaceData->m_unk0x1a6c]];
				gpRaceData->m_unk0x1a6c = gpRaceData->m_unk0x1a6c + 1;
				int changed2;
				((cLeagueTracks*) pMenuItems[17])->Update(&changed2, &sFeInputClear());
			}
			if (gpRaceData->m_unk0x1a6c >= 10) {
				Selected(m_depth) = 0;
				HighlightItem(4, 0);
				HighlightItem(0, 1);
				m_unk0x1f0[4] = 1;
				m_texts[4]->SetColour(&GreyedOutColour.m_value);
				m_unk0x1f0[1] = 1;
				m_texts[1]->SetColour(&GreyedOutColour.m_value);
			} else {
				m_unk0x1f0[0] = 0;
				m_texts[0]->SetColour((unsigned int*) &sFeColourArg(0xffffffff));
				m_unk0x1f0[2] = 0;
				m_texts[2]->SetColour((unsigned int*) &sFeColourArg(0xffffffff));
				m_unk0x1f0[3] = 0;
				m_texts[3]->SetColour((unsigned int*) &sFeColourArg(0xffffffff));
			}
			break;
		case 5:
			if (gpRaceData->m_unk0x00 == 2) {
				RestartMenu(tMenuControlSecondaries, tMenuHost);
			} else {
				RestartMenu(tMenuControlSecondaries, tMenuSplitScreen);
			}
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x1b:
		switch (item) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4: {
			int kind;
			switch (item) {
			case 1:
				kind = 2;
				break;
			case 2:
				kind = 3;
				break;
			case 3:
				kind = 1;
				break;
			case 4:
				kind = 4;
				break;
			default:
				kind = 0;
				break;
			}
			if (gpRaceData->m_unk0x08 == 2) {
				gpRaceData->m_kind[gpRaceData->m_unk0x1a70[0]] = kind;
			} else {
				gpRaceData->m_unk0x0c = kind;
			}
			gpGameData->m_unk0x7f9c = kind;
			if (gpRaceData->m_unk0x08 == 3) {
				if (demos->StateMenu(1) != 0) {
					m_unk0x21c = 1;
					PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
				} else {
					result = 0;
					PlayMenuSound(2);
				}
			} else if (gpRaceData->m_unk0x08 == 4) {
				PushMenu(tMenuChooseBonusGame, tMenuControlSameAsParent, 0);
			} else if (GetParentMenuType() == 4) {
				FinishMenu(0);
				m_unk0x1d8 = 3;
			} else {
				PushMenu(tMenuChooseTrack, tMenuControlSameAsParent, 0);
			}
			break;
		}
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x1c:
		switch (item) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4: {
			int kind;
			if (gpRaceData->m_unk0x08 == -1) {
				break;
			}
			item = item + 1;
			if (gpRaceData->m_unk0x08 == 2) {
				kind = gpRaceData->m_kind[gpRaceData->m_unk0x1a70[0]];
				gpRaceData->m_item[gpRaceData->m_unk0x1a70[0]] = item;
			} else {
				kind = gpRaceData->m_unk0x0c;
				gpRaceData->m_unk0x10 = item;
			}
			gpGameData->m_unk0x7fa0[kind] = item;
			if (gpRaceData->m_unk0x08 == 5) {
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				PushMenu(tMenuChooseNumberOfLaps, tMenuControlSameAsParent, 0);
			}
			break;
		}
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x1d:
		if (item == 0) {
			if (gpRaceData->m_unk0x08 == 2) {
				SaveMenuData();
				gpRaceData->m_unk0x1a70[0] = gpRaceData->m_unk0x1a70[0] + 1;
				if (gpRaceData->m_unk0x1a70[0] > gpRaceData->m_unk0x1a6c) {
					gpRaceData->m_unk0x1a6c = gpRaceData->m_unk0x1a70[0];
				}
				RestartMenu(tMenuControlSecondaries, tMenuLeague);
			} else if (demos->StateMenu(1) != 0) {
				m_unk0x21c = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
		} else {
			result = 0;
		}
		break;
	case 0x1e:
		switch (item) {
		case 0:
		case 1:
			gpRaceData->m_unk0x10 = item + 1;
			if (demos->StateMenu(1) != 0) {
				m_unk0x21c = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 5:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x1f:
		result = 0;
		if (item == 0) {
			int name;
			if (GetNameEntryString(0, &name) != 0) {
				gpGameData->m_controls.SetPlayerName(
					buf.FUN_0040af30((const wchar_t*) name),
					~(unsigned int) m_unk0x218 & 1
				);
				if (gpRaceData->m_unk0x04 != 0) {
					FinishMenu(0);
					m_unk0x1d8 = 2;
				} else {
					PushMenu(tMenuChooseRacer, tMenuControlSameAsParent, 0);
				}
			}
		}
		break;
	case 0x20:
		if (item == 0) {
			if (gpRaceData->m_unk0x08 == 4 && gpRaceData->m_unk0x0c == 0) {
				*(sFeProfileCopy*) FE_PLAYERS(gpRaceData)[~(unsigned int) m_unk0x218 & 1].m_unk0x20 =
					*(sFeProfileCopy*) g_unk0x554470->m_unk0x180[0x2d]; // 0x234
				PushMenu(tMenuConfirm, tMenuControlSameAsParent, 0);
			} else {
				PushMenu(tMenuChooseCar, tMenuControlSameAsParent, 0);
			}
		} else {
			result = 0;
		}
		break;
	case 0x21:
		if (item == 0) {
			if (gpRaceData->m_unk0x08 == 2) {
				if (gpRaceData->m_unk0x00 == 1 && m_unk0x218 == 1) {
					if (demos->StateMenu(2) != 0) {
						m_unk0x21c = 2;
						PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				} else {
					m_unk0x21c = m_unk0x218 | 1;
					PushMenu(tMenuLeague, tMenuControlSameAsParent, 0);
				}
			} else {
				PushMenu(tMenuConfirm, tMenuControlSameAsParent, 0);
			}
		} else {
			result = 0;
		}
		break;
	case 0x22:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				int flag = 1;
				if (gpRaceData->m_unk0x00 == 1 && m_unk0x218 == 1) {
					flag = 0;
					if (demos->StateMenu(2) != 0) {
						m_unk0x21c = 2;
						PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				}
				if (gpRaceData->m_unk0x00 == 2) {
					if (FE_NET->m_unk0x5c == 1) {
						if (FE_NET->StartServer() != 0) {
							PushMenu(tMenuLobby, tMenuControlSameAsParent, 0);
						}
					} else {
						PushMenu(tMenuChooseSession, tMenuControlSameAsParent, 0);
					}
				} else if (flag != 0) {
					if (demos->StateMenu(m_unk0x218 | 1) != 0) {
						m_unk0x218 = m_unk0x218 | 1;
						FinishMenu(1);
						m_unk0x1d8 = 1;
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				}
			} else if (gpRaceData->m_unk0x08 != 2 && (gpRaceData->m_unk0x00 != 2 || FE_NET->m_unk0x5c != 2)) {
				RestartMenu(tMenuControlSecondaries, tMenuChooseWorld);
			} else {
				RestartMenu(tMenuControlSecondaries, tMenuEnterName);
			}
		} else {
			result = 0;
		}
		break;
	case 0x23:
		switch (item) {
		case 0:
			if (demos->StateMenu(m_unk0x218) != 0) {
				PopMenu(1, 1);
				m_unk0x1d8 = 7;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 1:
			PushMenu(tMenuPauseRestartYesNo, tMenuControlSameAsParent, 0);
			break;
		case 2:
			PushMenu(tMenuPauseMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case 3:
			PushMenu(tMenuPauseSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case 4:
			if (gpRaceData->m_unk0x04 != 0) {
				m_unk0x204 = 4;
			} else {
				m_unk0x204 = 3;
			}
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x24:
		switch (item) {
		case 0:
			if (demos->StateMenu(m_unk0x218) != 0) {
				PopMenu(1, 1);
				m_unk0x1d8 = 7;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 1:
			PushMenu(tMenuPauseMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case 2:
			PushMenu(tMenuPauseSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case 3:
			if (gpRaceData->m_unk0x04 != 0) {
				m_unk0x204 = 4;
			} else {
				m_unk0x204 = 3;
			}
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 5:
			PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x25:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				if (demos->StateMenu(m_unk0x218) != 0) {
					FinishMenu(1);
					m_unk0x1d8 = 8;
				} else {
					result = 0;
					PlayMenuSound(2);
				}
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case 0xc:
	case 0xd:
	case 0xe:
	case 0xf:
	case 0x12:
	case 0x26:
	case 0x27:
		switch (item) {
		case 0:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x28:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				FinishMenu(1);
				m_unk0x1d8 = 0xd;
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case 0x2a:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				if (m_unk0x204 != 1 && m_unk0x204 != 2) {
					g_unk0x554470->LoadGame();
				} else {
					g_unk0x554470->FUN_004293b0();
				}
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case 0x2b:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				m_unk0x204 = 1;
				g_unk0x554470->FUN_004293b0();
			} else {
				StartNewRootMenu(tMenuMainMenu);
			}
		} else {
			result = 0;
		}
		break;
	case 0x29:
		switch (item) {
		case 1:
			if (demos->StateMenu(m_unk0x218) != 0) {
				PopMenu(1, 1);
				m_unk0x1d8 = 8;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 0:
			if (demos->StateMenu(m_unk0x218) != 0) {
				PopMenu(1, 1);
				m_unk0x1d8 = 9;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case 2:
			PopMenu(1, 1);
			m_unk0x1d8 = 0xc;
			break;
		case 3:
			PopMenu(1, 1);
			m_unk0x1d8 = 10;
			break;
		case 5:
			if (gpRaceData->m_unk0x04 != 0) {
				PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			} else {
				FinishMenu(1);
				m_unk0x1d8 = 0xd;
			}
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x2c:
		result = 0;
		break;
	case 0x2d:
		switch (item) {
		case 0:
			PopMenu(1, 1);
			m_unk0x1d8 = 7;
			break;
		case 1:
			m_unk0x204 = 4;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case 2:
			PopMenu(1, 1);
			m_unk0x1d8 = 10;
			break;
		default:
			result = 0;
			break;
		}
		break;
	case 0x2e:
		if (item == 0) {
			if (GetYesNoValue(0) != 0) {
				m_unk0x204 = 4;
				g_unk0x554470->LoadGame();
			} else {
				FinishMenu(1);
				m_unk0x1d8 = 4;
			}
		} else {
			result = 0;
		}
		break;
	case 0x2f:
		if (item >= 0 && item <= 3) {
			int kind;
			switch (item) {
			case 1:
				kind = 0xb;
				break;
			case 2:
				kind = 9;
				break;
			case 3:
				kind = 0xc;
				break;
			default:
				kind = 10;
				break;
			}
			g_unk0x554484->SetTargetJumpPoint(kind);
			FinishMenu(1);
			m_unk0x1d8 = 4;
		} else {
			result = 0;
		}
		break;
	case 0x30:
		if (item >= 0 && item <= 2) {
			g_unk0x554484->AwardCarBonus(item);
			if (gpRaceData->m_players[0] != 0) {
				gpRaceData->m_players[0]->FUN_0044abd0(5);
			}
			result = 0;
			FinishMenu(1);
			m_unk0x1d8 = 0xb;
		} else {
			result = 0;
		}
		break;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x422620
void cMenuManager::NotifyLoadSaveHasFinished(int p_flag)
{
	switch (Level(m_depth).m_screen) {
	case 0x2a:
		switch (m_unk0x204) {
		case 1:
		case 3:
		case 4:
			if (GetGrannyMenuType() == 0x2e && p_flag) {
				FinishMenu(1);
				m_unk0x1d8 = 4;
			} else if (GetRootMenuType() == 0x2b && p_flag) {
				StartNewRootMenu(tMenuMainMenu);
			} else {
				PopMenu(1, 1);
			}
			break;
		case 2:
			if (p_flag != 0) {
				FinishMenu(1);
				m_unk0x1d8 = 4;
			} else {
				RestartMenu(tMenuControlSecondaries, tMenuAdventure);
			}
		}
		break;
	case 0x2b:
		StartNewRootMenu(tMenuMainMenu);
		break;
	case 0x2e:
		FinishMenu(1);
		m_unk0x1d8 = 4;
		break;
	}
	m_unk0x204 = 0;
}

// Converts with the FPU's current rounding mode (hand-written fistp, as in flare.h).
inline int FrontEndFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// FUNCTION: LEGORACERS2 0x422710
void cMenuManager::SaveMenuData()
{
	switch (Level(m_depth).m_screen) {
	case 11: {
		const int* table = GetApp()->VTable0x7c() != 0 ? LanguageTableNTSC : LanguageTablePAL;
		int value = table[GetStringValue(0) * 2];
		if (value != gpGameData->m_language) {
			gpGameData->m_language = value;
			g_unk0x554470->SetNewLanguage(value);
		}
		break;
	}
	case 12:
		gpGameData->m_unk0xa4 = GetOnOffValue(0);
		break;
	case 10: {
		int a = FrontEndFloatToInt(GetSliderValue(0) * 9.0f) + 1;
		int b = FrontEndFloatToInt(GetSliderValue(1) * 9.0f) + 1;
		int c = FrontEndFloatToInt(GetSliderValue(2) * 4.0f) + 1;
		int changed = 0;
		if (a != gpGameData->m_unk0x20c || b != gpGameData->m_unk0x210 || c != gpGameData->m_unk0x214) {
			gpGameData->m_unk0x20c = a;
			changed = 1;
			gpGameData->m_unk0x210 = b;
			gpGameData->m_unk0x214 = c;
			((cDisplay*) gpRenderer)->SetOptions(gpGameData->m_unk0x20c, gpGameData->m_unk0x210, gpGameData->m_unk0x214);
		}
		int count = g_unk0x554470->m_unk0x4bc;
		if (count > 1) {
			int index = FrontEndFloatToInt(GetSliderValue(3) * (count - 1));
			sDisplayMode* entry = &g_unk0x554470->m_unk0x264[index];
			sDisplayMode cur;
			cur.m_width = gpDisplayChars->m_width;
			cur.m_height = gpDisplayChars->m_height;
			cur.m_bpp = gpDisplayChars->m_bpp;
			if (entry->m_width != cur.m_width || entry->m_height != cur.m_height || entry->m_bpp != cur.m_bpp) {
				if (g_unk0x554470->FUN_00429620(entry) != 0) {
					changed = 1;
				}
			}
		}
		if (changed) {
			gpGameData->m_unk0x218 = 0;
			gpGameData->m_unk0x21c = 0;
		}
		break;
	}
	case 13:
		gpGameData->m_unk0x9c = GetDialValue(0);
		break;
	case 14: {
		gpGameData->m_musicVolume = GetDialValue(0);
		break;
	}
	case 15: {
		int value = GetStringValue(0);
		if (value != gpGameData->m_unk0xa0) {
			gpGameData->m_unk0xa0 = value;
			g_unk0x554470->SetSoundQuality();
			g_unk0x5543f8.PlayMusic(0, 1);
		}
		break;
	}
	case 0x12: {
		unsigned int player = ~(unsigned int) m_unk0x218 & 1;
		gpGameData->m_unk0xa8[player] = GetOnOffValue(0);
		break;
	}
	case 0x1d: {
		int value = GetNumberValue(0);
		if (gpRaceData->m_unk0x08 == 2) {
			gpRaceData->m_value[gpRaceData->m_unk0x1a70[0]] = value;
		} else {
			((int*) gpGameData)[(gpRaceData->m_unk0x0c + 2) * 5 + gpRaceData->m_unk0x10] = value;
		}
		break;
	}
	case 0x20: {
		unsigned int player = ~(unsigned int) m_unk0x218 & 1;
		sFePlayerRec* rec = &FE_PLAYERS(gpRaceData)[player];
		gpGameData->m_unk0x7f8c[player] = GetMiniFigInfo(0, (int) &rec->m_unk0x324);
		if (rec->m_unk0x328 < 5) {
			rec->m_unk0x334 = 1;
		} else {
			rec->m_unk0x334 = 0;
		}
		break;
	}
	case 0x21: {
		unsigned int player = ~(unsigned int) m_unk0x218 & 1;
		sFePlayerRec* rec = &FE_PLAYERS(gpRaceData)[player];
		int value = GetCCData(0, rec->m_unk0x20);
		if (gpRaceData->m_unk0x08 != 4 || gpRaceData->m_unk0x0c != 0) {
			gpGameData->m_unk0x7f94[player] = value;
		}
		break;
	}
	case 0x26:
		gpGameData->m_musicVolume = GetDialValue(0);
		break;
	case 0x27:
		gpGameData->m_unk0x9c = GetDialValue(0);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x422b30
int cMenuManager::UpdateLeftRightMenuItems(sEdgeControlData* p_rect, int* p_hit, int* p_item)
{
	int changed;
	int result = 0;
	cMenuItem** page = pMenuItems;
	int count = 18;
	int selected = Selected(m_depth);
	sEdgeControlData rect;
	FUN_inline_ClearInput(&rect);
	*p_hit = 0;
	*p_item = -1;
	do {
		cMenuItem* item = *page;
		if (item && item->m_active) {
			if (item->m_id == selected) {
				rect = *p_rect;
			} else {
				rect.EdgeAxesBits = 0;
				rect.AxesBits = 0;
				rect.m_pressed = 0;
				rect.m_buttons = 0;
			}
			changed = -1;
			switch (item->Update(&changed, &rect)) {
			case 1:
				if (Level(m_depth).m_transient == 0) {
					PopMenu(1, 1);
					result = 1;
				} else {
					changed = 2;
				}
				break;
			case 2:
				SelectMenuItem();
				result = 1;
				break;
			}
			*p_hit = 1;
			if (changed != -1) {
				*p_item = changed;
			}
		}
		page++;
		count--;
	} while (count != 0);
	return result;
}

// FUNCTION: LEGORACERS2 0x422c60
void cMenuManager::UpdateDynamicMenuOptions(void* p_input)
{
	if (m_depth != 0 && m_state == 0) {
		switch (m_screen) {
		case 0x1a: {
			cMenuItem* item = pMenuItems[17];
			if (item->Update((int*) &p_input, (sEdgeControlData*) p_input) == 2) {
				SelectMenuItem();
			}
			if ((int) p_input != -1) {
				PlayMenuSound((int) p_input);
			}
			if ((m_unk0x1e0 & 1) && ((int*) item)[0x12] == 0) {
				SetControlsActive(1);
				return;
			}
			break;
		}
		case 0x17: {
			void* input = p_input;
			cMenuItem** page = &pMenuItems[14];
			for (int i = 3; i != 0; i--, page++) {
				if ((*page)->m_active) {
					(*page)->Update((int*) &p_input, (sEdgeControlData*) input);
				}
			}
			if ((m_unk0x1e0 & 1) &&
				((FE_NET->m_unk0x60 != 2 && FE_NET->m_unk0x64 != 4) || FE_NET->m_unk0x2a84 == 0)) {
				SetControlsActive(1);
				return;
			}
			break;
		}
		case 0x16:
			SetUpNetworkSessionsMenu();
			break;
		}
	}
}

// A name of up to 23 wide characters, as 0x422d60 uses it (the same inline members as gamemanager.h sPlayerName: the
// stores go through `this`, so the byte source is read again after each store).
struct sFeWideName {
	void FUN_inline_Clear() { m_chars[0] = 0; }
	void FUN_inline_Set(const wchar_t* p_text)
	{
		wchar_t* dst = m_chars;
		const wchar_t* src = p_text;

		while (*src != 0) {
			*dst = *src;
			dst++;
			src++;
		}

		*dst = *src;
	}
	void FUN_inline_Set(const char* p_text)
	{
		wchar_t* dst = m_chars;
		do {
			*dst++ = (unsigned char) *p_text;
		} while (*p_text++ != 0);
	}
	int FUN_inline_Equal(const sFeWideName& p_other) const
	{
		const wchar_t* a = p_other.m_chars;
		const wchar_t* b = m_chars;
		while (*b++ == *a) {
			if (*a++ == 0) {
				return 1;
			}
		}
		return 0;
	}

	wchar_t m_chars[24]; // 0x00
};

// FUNCTION: LEGORACERS2 0x422d60
void cMenuManager::SetUpNetworkSessionsMenu()
{
	int sel;
	if (m_depth == 0) {
		sel = -1;
	} else {
		sel = Selected(m_depth);
	}
	int found = -1;
	sFeWideName current;
	sFeWideName wide;
	if (sel < 0 || sel > 4) {
		current.FUN_inline_Clear();
		found = sel;
	} else {
		current.FUN_inline_Set(m_texts[sel]->m_text);
	}
	int matched = 0;
	sFeNetState* state = FE_NET;
	const char* record = state->m_names[0];
	for (int i = 0; i < 5; i++, record += 0x8c) {
		const char* name = record;
		if (i >= state->m_numNames || record == 0) {
			name = "----------";
		}
		wide.FUN_inline_Set(name);
		int keep = 1;
		if (!matched && name != "----------") {
			if (!wide.FUN_inline_Equal(current)) {
				keep = 0;
			} else {
				found = i;
				matched = 1;
			}
		}
		unsigned int color;
		if (name != "----------") {
			m_unk0x1f0[i] = 0;
			color = sFeColour(0xff, 0xff, 0xff, 0xff).m_value;
		} else {
			m_unk0x1f0[i] = 1;
			color = GreyedOutColour.m_value;
		}
		if (!keep || sel != i) {
			m_texts[i]->FUN_004b3980(wide.m_chars, 1, 0);
			m_texts[i]->SetColour(&color);
		}
	}
	if (found == -1) {
		for (int k = 0; k <= 5; k++) {
			if (IsOptionValid(k) != 0) {
				found = k;
				break;
			}
		}
	}
	Selected(m_depth) = found;
	HighlightItem(sel, 0);
	HighlightItem(found, 1);
}

// FUNCTION: LEGORACERS2 0x422f50
void cMenuManager::SetControlsActive(int p_flag)
{
	if (p_flag) {
		m_unk0x1e0 = m_unk0x1e0 & ~1;
	} else {
		m_unk0x1e0 = m_unk0x1e0 | 1;
	}
	HighlightItem(m_depth == 0 ? -1 : Selected(m_depth), 1);
}

// FUNCTION: LEGORACERS2 0x422fa0
void cMenuManager::FUN_00422fa0(int p_flag)
{
	if (p_flag) {
		m_unk0x1e0 = m_unk0x1e0 | 2;
	} else {
		m_unk0x1e0 = m_unk0x1e0 & ~2;
	}
	SetControlsActive(p_flag == 0);
}

// FUNCTION: LEGORACERS2 0x422fd0
void cMenuManager::SetActivePlayers(int p_style)
{
	Level(m_depth).m_style = p_style;
	m_unk0x218 = p_style;
}

// FUNCTION: LEGORACERS2 0x422ff0
void cMenuManager::FUN_00422ff0(int p_style)
{
	m_unk0x21c = p_style;
}

// FUNCTION: LEGORACERS2 0x423000
void cMenuManager::PlayMenuSound(int p_index)
{
	g_unk0x554470->m_unk0x154[p_index]->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x423020
int cMenuManager::IsOptionValid(int p_index)
{
	if (p_index < 0 || p_index > 5 || m_texts[p_index]->m_text[0] == 0 || (p_index <= 4 && m_unk0x1f0[p_index] != 0)) {
		return 0;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x423060
void cMenuManager::FindNumMenuOptions()
{
	m_numTexts = 0;
	cTextString** text = m_texts;
	for (int i = 6; i != 0; i--, text++) {
		if ((*text)->m_text[0] != 0) {
			m_numTexts++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x423090
int cMenuManager::FindMenuMaxStringWidth(float* p_pos, float* p_size)
{
	if (m_state == 1) {
		return 0;
	}
	p_pos[0] = m_unk0x1b8;
	p_pos[1] = m_unk0x1bc;
	p_size[0] = m_unk0x1c0;
	p_size[1] = m_unk0x1c4;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4230d0
void cMenuManager::GetMenuBounds(float* p_pos, float* p_size)
{
	p_pos[0] = m_unk0x1c8;
	p_pos[1] = m_unk0x1cc;
	p_size[0] = m_unk0x1d0;
	p_size[1] = m_unk0x1d4;
}

// FUNCTION: LEGORACERS2 0x423100
float cMenuManager::GetMaxTrackNameWidth(int p_group, cTextString* p_text)
{
	float widest = 0;
	for (int group = 0; group < 5; group++) {
		if (p_group == -1 || p_group == group) {
			int count = 5;
			int base;
			switch (group) {
			case 1:
				base = 0x8d;
				break;
			case 2:
				base = 0x97;
				break;
			case 3:
				base = 0x9c;
				break;
			case 4:
				base = 0xa1;
				break;
			default:
				base = 0x92;
				count = 4;
			}
			for (int i = 0; i < count; i++) {
				p_text->FUN_004b3b10(i + base, 0, 0);
				float width = p_text->m_width;
				if (width > widest) {
					widest = width;
				}
			}
		}
	}
	return widest;
}

// FUNCTION: LEGORACERS2 0x4231d0
int cMenuManager::GetParentMenuType()
{
	int depth = m_depth;
	if (depth < 2) {
		return -1;
	}
	if (Level(depth).m_item != Level(depth - 1).m_item) {
		return -1;
	}
	return Level(depth - 1).m_screen;
}

// FUNCTION: LEGORACERS2 0x423200
int cMenuManager::GetGrannyMenuType()
{
	int depth = m_depth;
	if (depth < 3) {
		return -1;
	}
	if (Level(depth - 1).m_item != Level(depth - 2).m_item) {
		return -1;
	}
	return Level(depth - 2).m_screen;
}

// FUNCTION: LEGORACERS2 0x423230
int cMenuManager::GetRootMenuType()
{
	int depth = m_depth;
	while (depth > 0) {
		depth--;
		if (Level(depth + 1).m_transient != 0) {
			goto found;
		}
	}
	return -1;
found:
	return Level(depth + 1).m_screen;
}

// FUNCTION: LEGORACERS2 0x423260
void cMenuManager::FindMenuBounds()
{
	*(sVec2*) &m_unk0x1b8 = sVec2(1.0f, 1.0f);
	*(sVec2*) &m_unk0x1c0 = sVec2(0.0f, 0.0f);
	sVec2& mn = *(sVec2*) &m_unk0x1b8;
	sVec2& mx = *(sVec2*) &m_unk0x1c0;
	cTextString** text = m_texts;
	int i;
	for (i = 8; i != 0; i--, text++) {
		if ((*text)->m_text[0] != 0) {
			sVec2 topLeft;
			sVec2 bottomRight;
			(*text)->GetStringBounds(&topLeft, &bottomRight);
			if (topLeft.m_x < mn.m_x) {
				mn.m_x = topLeft.m_x;
			}
			if (topLeft.m_y < mn.m_y) {
				mn.m_y = topLeft.m_y;
			}
			if (bottomRight.m_x > mx.m_x) {
				mx.m_x = bottomRight.m_x;
			}
			if (bottomRight.m_y > mx.m_y) {
				mx.m_y = bottomRight.m_y;
			}
		}
	}
	cMenuItem** page = pMenuItems;
	for (i = 18; i != 0; i--, page++) {
		cMenuItem* item = *page;
		if (item != 0 && item->m_active != 0 && item->m_unk0x24 == 0) {
			sVec2 lo = item->m_boundsMin;
			sVec2 hi = item->m_boundsMax;
			if (lo.m_x < mn.m_x) {
				mn.m_x = lo.m_x;
			}
			if (lo.m_y < mn.m_y) {
				mn.m_y = lo.m_y;
			}
			if (hi.m_x > mx.m_x) {
				mx.m_x = hi.m_x;
			}
			if (hi.m_y > mx.m_y) {
				mx.m_y = hi.m_y;
			}
		}
	}
	switch (m_screen) {
	case 0x16: {
		sVec2 lo;
		sVec2 hi;
		lo.m_x = m_unk0x1b0.m_x - 0.25f;
		hi.m_x = m_unk0x1b0.m_x + 0.25f;
		if (lo.m_x >= 0.0f) {
			m_unk0x1b8 = lo.m_x;
		}
		if (hi.m_x >= 0.0f) {
			m_unk0x1c0 = hi.m_x;
		}
		break;
	}
	case 0x17:
		if (FE_NET->m_unk0x5c == 1) {
			sVec2 topLeft;
			sVec2 bottomRight;
			m_texts[1]->FUN_004b3b10(0x10b, 1, 0);
			m_texts[1]->GetStringBounds(&topLeft, &bottomRight);
			if (topLeft.m_x < mn.m_x) {
				mn.m_x = topLeft.m_x;
			}
			if (topLeft.m_y < mn.m_y) {
				mn.m_y = topLeft.m_y;
			}
			if (bottomRight.m_x > mx.m_x) {
				mx.m_x = bottomRight.m_x;
			}
			if (bottomRight.m_y > mx.m_y) {
				mx.m_y = bottomRight.m_y;
			}
			m_texts[1]->FUN_004b3b10(0xf3, 1, 0);
		}
		break;
	}
}

// FUNCTION: LEGORACERS2 0x423540
float cMenuManager::FUN_00423540(float p_scaleX, float p_scaleY)
{
	float widest = 0;
	for (int i = 0; i <= 7; i++) {
		cTextString* text = m_texts[i];
		if (text->m_text[0] != 0) {
			float width = text->m_width;
			if (i == 6) {
				width = width * p_scaleX;
			} else if (i == 7) {
				width = width * p_scaleY;
			}
			if (width > widest) {
				widest = width;
			}
		}
	}
	return widest;
}

// FUNCTION: LEGORACERS2 0x4235a0
void cMenuManager::HighlightItem(int p_index, int p_selected)
{
	cTextString* text = m_texts[p_index];
	if (p_selected) {
		if ((~m_unk0x218 & 1) == 0) {
			p_index = NiceRedColour.m_value;
		} else {
			p_index = NiceBlueColour.m_value;
		}
		text->SetColour((unsigned int*) &p_index);
		if (m_numTexts > 1 && (m_unk0x1e0 & 1) == 0) {
			text->m_desc.m_flags |= 0x40;
			return;
		}
	} else {
		p_index = -1;
		text->SetColour((unsigned int*) &p_index);
	}
	text->m_desc.m_flags &= ~0x40;
}

// FUNCTION: LEGORACERS2 0x423640
void cMenuManager::StartYesNoSubMenu(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
{
	if (m_unk0x208 == 0) {
		m_unk0x20c->Begin(-1, (const sVec2*) p_a, p_b, p_c, p_d, p_e, p_f, 0.8f, 1, 1);
		m_unk0x208 = 1;
		m_unk0x1e4 = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4236a0
void cMenuManager::SetMenuClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	int i;
	for (i = 0; i < 8; i++) {
		m_texts[i]->SetClipWindow(p_min, p_max);
	}
	for (i = 0; i < 18; i++) {
		cMenuItem* page = pMenuItems[i];
		if (page && page->m_active && page->m_unk0x24 == 0 && page->m_unk0x1c == 0 && page->m_unk0x20 == 0) {
			page->SetClipWindow(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x423710
void cMenuManager::SetTabClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	int i;
	for (i = 9; i < 14; i++) {
		m_texts[i]->SetClipWindow(p_min, p_max);
	}
	m_sprite->SetClipWindow(p_min, p_max);
	cMenuItem* page = pMenuItems[17];
	if (page && page->m_active) {
		page->SetClipWindow(p_min, p_max);
	}
}

// FUNCTION: LEGORACERS2 0x423770
float cMenuManager::GetDialValue(int p_id)
{
	for (int i = 0; i < 1; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cDial*) item)->m_value;
		}
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4237a0
float cMenuManager::GetSliderValue(int p_id)
{
	for (int i = 3; i < 7; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cSlider*) item)->m_value;
		}
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4237e0
int cMenuManager::GetOnOffValue(int p_id)
{
	for (int i = 7; i < 8; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cOnOff*) item)->m_state;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423810
int cMenuManager::GetYesNoValue(int p_id)
{
	for (int i = 1; i < 2; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cOnOff*) item)->m_state;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423840
int cMenuManager::GetNumberValue(int p_id)
{
	for (int i = 8; i < 9; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cNumberSelect*) item)->m_value;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423870
int cMenuManager::GetStringValue(int p_id)
{
	for (int i = 9; i < 10; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			return ((cStringSelect*) item)->m_selected;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4238a0
int cMenuManager::GetMiniFigInfo(int p_id, int p_value)
{
	int result = -1;
	for (int i = 10; i < 11; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			result = ((cMiniFigSelect*) item)->GetMiniFigInfo((sHudIconEntry*) p_value);
			break;
		}
	}
	return result;
}

struct sFrontEndBlob {
	int m_data[0xbd];
};

// FUNCTION: LEGORACERS2 0x4238e0
int cMenuManager::GetCCData(int p_id, int* p_out)
{
	for (int i = 11; i < 12; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			sFrontEndBlob* blob = 0;
			int result = ((cCarSelect*) item)->GetCCData((sHudModel**) &blob);
			if (blob == 0) {
				return result;
			}
			*(sFrontEndBlob*) p_out = *blob;
			return result;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423940
int cMenuManager::GetNameEntryString(int p_id, int* p_out)
{
	for (int i = 12; i < 13; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			int value = (int) ((sPageFlag*) item)->GetName();
			*p_out = value;
			return value != 0;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423980
int cMenuManager::GetControllerConfigMapping(int p_id, int p_value)
{
	for (int i = 13; i < 14; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			sPageMode* mode = (sPageMode*) item;
			if (mode->m_mode == 0xe) {
				mode->FUN_00416a80(p_value);
				return 1;
			}
			return 0;
		}
	}
	return 1;
}
