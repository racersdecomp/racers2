#include "speedconv.h"
#include "frontend.h"
#include "fontset.h"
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
#include "pausemode.h"

// Static initialisers of this unit. 0x41c000/10 is the 2 pi pair from maths.h; 0x41c020 - 0x41c060 are the
// three pairs of gamestatics.h (noname, 1 / 0.5, 1 / 0.25); the rest follow in source order. Each
// pair is a jmp thunk plus the initialiser; the globals are at 0x561238 - 0x561758.
#include "gamestatics.h"
#include "startlights.h"
#include "aisupervisor.h"

// ci-ui merge: views forward inline to the real classes (gamenet.h cNetworkControl, controlconfig.h cControllerConfig).
#include "gamenet.h"
#include "controlconfig.h"
#include "hudgraphics.h"
#include "hudmodelselect.h"
#include "menuscreens.h"
#include "gameflow.h"
#include "tipbox.h"
#include "soundmanager.h"
#include "vec2.h"



// sVec2 (a pair of floats with a constructor): frontend.h.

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
const sVec2 StandardMenuPos(0.7f, 0.5f);

// GLOBAL: LEGORACERS2 0x561708
const sVec2 PauseMenuPos(0.5f, 0.45f);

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

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56123c
float g_menuTitleOffset = -(g_unk0x530298 * 0.5f + g_unk0x530294 * 2.5f);

// GLOBAL: LEGORACERS2 0x561728
const sVec2 DefaultHelpTextOutMenuPos(0.5f, 0.95f);

// GLOBAL: LEGORACERS2 0x561758
sVec2 MenuTabOffset(0.04f, 0.02f);

// GLOBAL: LEGORACERS2 0x561714
sFeColour NiceRedColour(0x62, 0x6a, 0xff, 0xff);

// GLOBAL: LEGORACERS2 0x561238
sFeColour NiceBlueColour(0xc8, 0x6a, 0x62, 0xff);

// GLOBAL: LEGORACERS2 0x561700
sFeColour GreyedOutColour(0xff, 0xff, 0xff, 0x80);

// GLOBAL: LEGORACERS2 0x561748
const sFeColourPair MenuTitleColours;

// GLOBAL: LEGORACERS2 0x561720
const sVec2 SparkyFoyerMenuPos(0.3f, 0.5f);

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
FE_SIZE_CHECK(chkMode, cControllerConfig, 0x18c);
FE_SIZE_CHECK(chkUnk88, cLobbyDetailsDisplay, 0x88);
FE_SIZE_CHECK(chkUnkC4, cLeagueTracks, 0xc4);
FE_SIZE_CHECK(chkSettings, sGameData, 0x7fbc);

// The Game Manager members this unit reads (0x554470 cSecondaryManager, 0x554488, 0x5544b0, 0x5544c4, 0x554484,
// 0x5544c0) and the settings / game state blocks at 0x554528 / 0x55c4e4 (manager +0x130 / +0x80ec, reached
// through gpGameData / gpRaceData): gamemanager.h, terrain.h.
// 0x53ed54 - 0x53ef13 (the sound / car file / car range tables): gameflow.cpp (Secondaries.cpp .data, gtu1).

// GLOBAL: LEGORACERS2 0x5302ac
extern const float g_unk0x5302ac = 0.5f;

// 0x530380 (1 / 6) is a shared __real constant (hud.cpp uses it too): not annotated, a literal below.

// 0x530384 (0.18666667) is a literal in 0x41d360 (memory operand of fadd).

// FUNCTION: LEGORACERS2 0x41c310
cMenuManager::cMenuManager(sInitMenuManager* p_desc)
	: cObject(tGeneral, p_desc, 0), m_depth(0), m_screen(tMenuTypeInvalid), m_target(tMenuTypeInvalid), m_menuHasStarted(0), m_fadeMode(tMenuFadeModeNormal), m_menuReturnVal(tMenuReturnNoAction),
	  m_menuHasTab(0), m_menuFlags(0), m_menuCancellable(0), m_menuTransparent(0), m_loadSaveState(tMenuLoadSaveInactive), m_yesNoSubMenuActive(0), m_pYesNoSubItem(0),
	  m_lastYesNoMenuResult(0), m_yesNoSubMenuCurrTask(tYesNoSubMenuTaskNone), m_activePlayers(3), m_nextActivePlayers(0), m_mousePosition(-1.0f, -1.0f),
	  m_mouseActiveItem(-1), m_numTexts(0), m_sprite(0)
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

	sTextStringProps desc;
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
	desc.m_viewport = tOverlayCameraFull;
	desc.m_clip[1] = corner;
	desc.m_font = 0;
	desc.m_layer = 9;
	for (int i = 0; i < 14; i++) {
		m_texts[i] = g_overlayManager.GetTextString(desc, -1);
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

// FUNCTION: LEGORACERS2 0x41c500
void cMenuManager::ModeInitialise(eMenuMode p_flag)
{
	gTheGameManager.m_pOverlayTextureManager->LoadMenuTextures(p_flag);
	CreateMenuItems(p_flag);
	gTheGameManager.m_pSecondaryManager->m_pMenuBoxManager->Begin((eMBMMode) ((p_flag != 0) + 1)); // tMBMModeSecondaries / tMBMModeRace

	sOverlayProps desc;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(0.0f, 0.0f);
	desc.m_texture = cTextureRect(-1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	desc.m_mode = tOverlayFlagCentred;
	desc.m_layer = 8;
	m_sprite = g_overlayManager.GetOverlay(desc);
	m_sprite->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x41c680
void cMenuManager::ModeShutDown(eMenuMode p_flag)
{
	if (m_sprite) {
		m_sprite->Free();
		m_sprite = 0;
	}
	gTheGameManager.m_pSecondaryManager->m_pMenuBoxManager->End();
	DestroyMenuItems(p_flag);
	gTheGameManager.m_pOverlayTextureManager->RemoveMenuTextures(p_flag);
}

// FUNCTION: LEGORACERS2 0x41c6d0
void cMenuManager::FixUpFonts()
{
	cLegoFontManager* fonts = gTheGameManager.m_pFontManager;
	cFont* largeFont = fonts->m_pFonts[FontHandleMenu];
	cFont* smallFont = fonts->m_pFonts[FontHandleMenuTitle];
	for (int i = 0; i < 14; i++) {
		cFont* font = (i == 6) ? smallFont : largeFont;
		if (m_texts[i]) {
			m_texts[i]->SetFont(*font);
		}
	}
}

// FUNCTION: LEGORACERS2 0x41c710
void cMenuManager::CreateMenuItems(eMenuMode p_flag)
{
	CreateUbiquitousMenuItems();
	if (p_flag == tMenuModeSecondaries) {
		CreateSecondaryOnlyMenuItems();
	}
}

// FUNCTION: LEGORACERS2 0x41c730
void cMenuManager::DestroyMenuItems(eMenuMode p_flag)
{
	if (p_flag == tMenuModeSecondaries) {
		DestroySecondaryOnlyMenuItems();
	}
	DestroyUbiquitousMenuItems();
}

// FUNCTION: LEGORACERS2 0x41c750
void cMenuManager::CreateUbiquitousMenuItems()
{
	cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenu];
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

	m_pYesNoSubItem = new cYesNo;
	m_pYesNoSubItem->Initialise(font);
}

// FUNCTION: LEGORACERS2 0x41c810
void cMenuManager::DestroyUbiquitousMenuItems()
{
	if (m_pYesNoSubItem) {
		m_pYesNoSubItem->ShutDown();
		delete m_pYesNoSubItem;
		m_pYesNoSubItem = 0;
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
	cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenu];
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

	page = new cControllerConfig;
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
eMenuReturnType cMenuManager::UpdateMenu(float p_dt, eMenuControllers p_item, sEdgeControlData* p_extra, cSecondaryControls* p_input)
{
	int depth = m_depth;
	if (depth > 0 && p_item != Level(depth).m_item) {
		return tMenuReturnNoAction;
	}
	m_menuHasStarted = 1;
	eMenuReturnType result;
	int active = 1;
	if (depth == 0 && m_yesNoSubMenuActive == 0) {
		active = 0;
	}
	if ((m_menuFlags & 1) != 0) {
		active = 0;
	}
	if (m_fadeMode != tMenuFadeModeNormal) {
		active = 0;
	}
	sEdgeControlData rect;
	FUN_inline_ClearInput(&rect);
	if (p_input != 0) {
		for (int i = 0; i <= 2; i++) {
			if (p_input->IsControllerActive(i)) {
				rect.MergeControlData(*p_input->GetEdgeControlData(i));
			}
		}
	}
	if (p_extra != 0) {
		rect.MergeControlData(*p_extra);
	}
	cMouseControl* mouse = gTheGameManager.m_pSecondaryManager->m_cursor;
	if (mouse != 0) {
		mouse->SetCursorActive(0);
	}
	m_mouseActiveItem = -1;
	if ((m_menuFlags & 2) != 0 && (rect.m_pressed != 0 || (mouse != 0 && mouse->m_enabled != 0 && mouse->m_pressed != 0))) {
		SetWaitForKeyPress(0);
		gTheGameManager.m_pSecondaryManager->m_pMessageBox->End();
		return tMenuReturnNoAction;
	}
	if (m_deBounce != 0) {
		if (rect.m_pressed == 0) {
			m_deBounce = 0;
		} else {
			active = 0;
		}
	}
	if (m_yesNoSubMenuActive != 0 && active != 0) {
		// A pop-up choice page is open: it takes the input.
		int choice = -1;
		result = tMenuReturnNoAction;
		int r = m_pYesNoSubItem->Update(choice, rect);
		bool accept = (rect.m_pressed & 1) != 0 || r == 2;
		if (accept || (rect.m_pressed & 0x202) != 0) {
			if (accept) {
				m_lastYesNoMenuResult = m_pYesNoSubItem->m_selected;
				choice = 0;
			} else {
				m_lastYesNoMenuResult = 0;
				choice = 1;
			}
			m_pYesNoSubItem->End();
			eYesNoSubMenuTasks mode = m_yesNoSubMenuCurrTask;
			m_yesNoSubMenuActive = 0;
			m_yesNoSubMenuCurrTask = tYesNoSubMenuTaskNone;
			switch (mode) {
			case tYesNoSubMenuTaskQuitGame:
				if (m_lastYesNoMenuResult != 0) {
					result = tMenuReturnExitGame;
				} else {
					result = tMenuReturnNoAction;
				}
				break;
			case tYesNoSubMenuTaskContinueAdventure:
				if (m_lastYesNoMenuResult != 0) {
					gTheGameManager.m_pStoryManager->StartLoadedAdventure();
					FinishMenu(1);
					m_menuReturnVal = tMenuReturnAdventure;
				} else {
					result = tMenuReturnNoAction;
				}
				break;
			case tYesNoSubMenuTaskLeagueConfirm:
				if (m_lastYesNoMenuResult != 0) {
					gpRaceData->m_currLeagueRace = 0;
					gpRaceData->m_numLeagueWins = 0;
					gpRaceData->m_worldID = gpRaceData->m_leagueWorldIDs[0];
					gpRaceData->m_trackID = gpRaceData->m_leagueTrackIDs[0];
					gpRaceData->m_numberOfLaps = gpRaceData->m_leagueNumLaps[0];
					FinishMenu(1);
					m_menuReturnVal = tMenuReturnRace;
				} else {
					result = tMenuReturnNoAction;
				}
				break;
			default:
				result = tMenuReturnFinished;
				break;
			}
		}
		if (choice != -1) {
			PlayMenuSound(choice);
		}
		return result;
	}
	if (m_numTexts == 0 && m_fadeMode == tMenuFadeModeNormal) {
		return tMenuReturnNoAction;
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
					m_mouseActiveItem = i;
					break;
				}
			}
			float pos[2];
			mouse->GetCursorPosition(*((sVec2*) pos));
			bool mouseMoved = AbsBits(m_mousePosition.m_x - pos[0]) > 0.0001f || AbsBits(m_mousePosition.m_y - pos[1]) > 0.0001f;
			if (mouseMoved) {
				if (m_mouseActiveItem != -1) {
					step = m_mouseActiveItem - sel;
				}
				m_mousePosition.m_x = pos[0];
				m_mousePosition.m_y = pos[1];
			}
			if (clickLeft != 0 && m_mouseActiveItem != -1) {
				step = m_mouseActiveItem - sel;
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
			int result = UpdateLeftRightMenuItems(rect, hit, item);
			if (hit != 0 && item != -1) {
				PlayMenuSound(item);
			}
			if (result != 0) {
				goto finish;
			}
		}
		if ((rect.m_pressed & 1) != 0 || (clickLeft != 0 && m_mouseActiveItem == cur)) {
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
		if (m_screen == tMenuRacePause || m_screen == tMenuFoyerPause) {
			if ((rect.m_pressed & 0x42) != 0) {
				PopMenu(0, 1);
				PlayMenuSound(1);
				m_menuReturnVal = tMenuReturnResume;
			}
		}
		else if (m_screen == tMenuMainMenu) {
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
	UpdateDynamicMenuOptions(rect);
	result = tMenuReturnNoAction;
	if (m_fadeMode != tMenuFadeModeNormal) {
		result = UpdateMenuFade(p_dt);
	}
	else if (mouse != 0 && m_mouseActiveItem != -1) {
		mouse->SetCursorActive(1);
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x41d100
eMenuReturnType cMenuManager::UpdateMenuFade(float p_dt)
{
	eMenuReturnType result = tMenuReturnNoAction;
	p_dt = p_dt + m_timer;
	m_timer = p_dt;
	if (m_fadeMode == tMenuFadeModeFadeOut && p_dt >= g_unk0x530284 * 0.5f) {
		RemoveMenu(0);
		if (m_depth > 0) {
			m_screen = m_target;
			if (m_target != tMenuTypeInvalid) {
				CreateMenu(m_target, Selected(m_depth));
			}
		}
		m_fadeMode = tMenuFadeModeFadeIn;
		m_timer = m_timer - g_unk0x530284 * 0.5f;
	}

	if (m_fadeMode == tMenuFadeModeFadeIn && g_unk0x530284 * 0.5f <= m_timer) {
		result = m_menuReturnVal;
		m_fadeMode = tMenuFadeModeNormal;
		m_timer = 0;
		m_menuReturnVal = tMenuReturnNoAction;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x41d1e0
void cMenuManager::UpdateMenuTab(int p_flag)
{
	if (m_menuHasTab != 0) {
		sVec2 size;
		sVec2 max;
		sVec2 pos;
		pos.m_x = m_menuBoundMax.m_x;
		pos.m_y = m_menuBoundMin.m_y;
		pos.m_x = MenuTabOffset.m_x + pos.m_x;
		pos.m_y = MenuTabOffset.m_y + pos.m_y;
		if (p_flag != 0) {
			max.m_x = 0.0f;
			max.m_y = 0.0f;
			for (int i = 0; i <= 5; i++) {
				if (m_texts[i]->m_text[0] != 0) {
					SetUpMenuTab(0, m_screen, i, *(sVec2*) &pos, *(sVec2*) &size);
					if (size.m_x > max.m_x) {
						max.m_x = size.m_x;
					}
					if (size.m_y > max.m_y) {
						max.m_y = size.m_y;
					}
				}
			}
			size = max;
			*(sVec2*) &m_menuTabBoundMin.m_x = pos;
			*(sVec2*) &m_menuTabBoundMax.m_x = pos;
			*(sVec2*) &m_menuTabBoundMax.m_x += max;
		} else {
			size = *(sVec2*) &m_menuTabBoundMax.m_x;
			size.m_x = size.m_x - m_menuTabBoundMin.m_x;
			size.m_y = size.m_y - m_menuTabBoundMin.m_y;
		}
		SetUpMenuTab(1, m_screen, Selected(m_depth), *(sVec2*) &pos, *(sVec2*) &size);
	}
}

// Lays out (p_a == 0: measures only) or places (p_a == 1) the texts and the sprite of the current
// screen at p_pos; p_size receives the extent.
/// FUNCTION: LEGORACERS2 0x41d360
void cMenuManager::SetUpMenuTab(int p_a, eMenuType p_b, int p_c, const sVec2& p_pos, sVec2& p_size)
{
	if (m_menuHasTab == 0) {
		return;
	}
	cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
	if (p_a == 0) {
		*(sVec2*) ((float*) &p_size) = sVec2(0.0f, 0.0f);
	}
	float top = 0.0f;
	sFrontEndPoint ext;
	ext.m_x = 0.0f;
	ext.m_y = 0.0f;
	int count = 9;
	cTextureRect tex;
	float yoff;
	int id;
	switch (m_screen) {
	case tMenuChooseTrack: {
		sFrontEndPoint at;
		at = *(sVec2*) ((float*) &p_pos);
		at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
		count = 10;
		cTextString* title = m_texts[9];
		switch (gpRaceData->m_raceType) {
		case tRaceTypeInvalid:
			id = 0x69;
			break;
		case tRaceTypeArcade:
			id = 0x68;
			break;
		case tRaceTypeLeague:
			id = 0x78;
			break;
		case tRaceTypeTimeAttack:
			id = 0x6a;
			break;
		default:
			id = -1;
			break;
		}
		title->SetText(id, 9, 0);
		title->SetScale(g_unk0x5302ac);
		title->SetPosition(*((sVec2*) &at), -1);
		sRaceData* state = gpRaceData;
		int index = state->m_worldID;
		if (state->m_raceType == tRaceTypeLeague) {
			index = state->m_leagueWorldIDs[state->m_currLeagueRace];
		}
		tex = *table->FUN_inline_Entry(0x106 + index);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.02f;
		if ((state->m_raceType == tRaceTypeTimeAttack || state->m_raceType == tRaceTypeInvalid) && p_c >= 0 && p_c <= 4) {
			at = *(sVec2*) ((float*) &p_pos);
			float ilm = at.m_x;
			at.m_x = ((float*) &p_size)[0] * 0.5f + ilm;
			at.m_y += 0.18666667f;
			cTextString* label = m_texts[10];
			label->SetText(0xa6, 5, 0);
			label->SetScale(g_unk0x5302ac);
			label->SetPosition(*((sVec2*) &at), -1);
			at.m_y = at.m_y + 0.02f;
			sBestTime name = *gpGameData->m_bestTimes.GetBestLapTime(
				gpRaceData->m_worldID, p_c + 1);
			cTimerText timeText(name.m_time, ':');
			cTextString* time = m_texts[11];
			time->SetText((unsigned char*) timeText.m_text, 5, 0);
			time->SetScale(g_unk0x5302ac);
			time->SetPosition(*((sVec2*) &at), -1);
			at.m_y = at.m_y + 0.03f;
			count = 0xd;
			cTextString* who = m_texts[12];
			who->SetText(name.m_playerName.m_chars, 1, 0);
			who->SetScale(g_unk0x5302ac);
			who->SetPosition(*((sVec2*) &at), -1);
		} else {
			m_texts[10]->SetText(-1, 0, 0);
			m_texts[11]->SetText(-1, 0, 0);
			m_texts[12]->SetText(-1, 0, 0);
			m_texts[13]->SetText(-1, 0, 0);
		}
		break;
	}
	case tMenuChooseBonusGame: {
		sRaceData* state = gpRaceData;
		tex = *table->FUN_inline_Entry(0x106 + state->m_worldID);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.0f;
		if (p_c >= 0 && p_c <= 4) {
			sFrontEndPoint at;
			at = *(sVec2*) ((float*) &p_pos);
			at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
			at.m_y = at.m_y + 0.16666667f;
			sBestTime name = *gpGameData->m_bestTimes.GetBestBonusTime(gpRaceData->m_worldID, p_c);
			cTimerText timeText(name.m_time, ':');
			count = 10;
			cTextString* text = m_texts[9];
			text->SetText(0xaf, 5, 0);
			text->CatText((unsigned char*) timeText.m_text, 1);
			text->SetScale(g_unk0x5302ac);
			text->SetPosition(*((sVec2*) &at), -1);
		} else {
			m_texts[9]->SetText(-1, 0, 0);
		}
		break;
	}
	case tMenuLeague: {
		cLeagueTracks* page = (cLeagueTracks*) pMenuItems[17];
		sVec2 min = page->m_boundsMin;
		sVec2 max = page->m_boundsMax;
		*(sVec2*) ((float*) &p_size) = max;
		((float*) &p_size)[0] = ((float*) &p_size)[0] - min.m_x;
		((float*) &p_size)[1] = ((float*) &p_size)[1] - min.m_y;
		top = ((float*) &p_size)[1] + ((float*) &p_pos)[1];
		sFrontEndPoint at;
		at = *(sVec2*) ((float*) &p_pos);
		at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
		page->SetNewPosition(*(sVec2*) &at);
		goto measure;
	}
	case tMenuConfirm: {
		sFrontEndPoint at;
		at = *(sVec2*) ((float*) &p_pos);
		at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
		count = 10;
		cTextString* title = m_texts[9];
		switch (gpRaceData->m_raceType) {
		case tRaceTypeInvalid:
			id = 0x69;
			break;
		case tRaceTypeArcade:
			id = 0x68;
			break;
		case tRaceTypeLeague:
			id = 0x78;
			break;
		case tRaceTypeTimeAttack:
			id = 0x6a;
			break;
		case tRaceTypeBonusGame:
			id = 0x141;
			break;
		case tRaceTypeBattle:
			id = 0x79;
			break;
		default:
			id = -1;
			break;
		}
		title->SetText(id, 9, 0);
		title->SetScale(g_unk0x5302ac);
		title->SetPosition(*((sVec2*) &at), -1);
		tex = *table->FUN_inline_Entry(0x106 + gpRaceData->m_worldID);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.02f;
		at = *(sVec2*) ((float*) &p_pos);
		at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
		at.m_y += 0.18666667f;
		if (gpRaceData->m_raceType != tRaceTypeBattle) {
			char digits[4];
			digits[0] = 0;
			if (gpRaceData->m_raceType == tRaceTypeBonusGame) {
				id = (gpRaceData->m_trackID != 1) + 0xad;
			} else {
				switch (gpRaceData->m_worldID) {
				case tWorldArctic:
					id = 0x8d;
					break;
				case tWorldDino:
					id = 0x97;
					break;
				case tWorldMars:
					id = 0x9c;
					break;
				case tWorldXalax:
					id = 0xa1;
					break;
				default:
					id = 0x92;
					break;
				}
				id += gpRaceData->m_trackID - 1;
				if (gpRaceData->m_raceType != tRaceTypeTimeAttack) {
					int value = gpGameData->m_numberOfLapsPerTrack[gpRaceData->m_trackID + gpRaceData->m_worldID * 5 - 1];
					digits[0] = (char) (value / 10 % 10 + '0');
					digits[1] = (char) (value % 10 + '0');
					digits[2] = 0;
				}
			}
			count = 0xb;
			cTextString* detail = m_texts[10];
			detail->SetText(id, 5, 0);
			if (digits[0] != 0) {
				detail->CatText((unsigned char*) digits, 1);
			}
			detail->SetScale(g_unk0x5302ac);
			detail->SetPosition(*((sVec2*) &at), -1);
		}
		break;
	}
	case tMenuSFXAdjust:
	case tMenuMusicAdjust:
		tex = *table->FUN_inline_Entry(0xaa);
		ext = sVec2(0.125f, 0.16666667f);
		yoff = 0.0f;
		break;
	default:
		return;
	}
	if (tex.m_page != -1) {
		sFrontEndPoint at;
		at = *(sVec2*) ((float*) &p_pos);
		float y = at.m_y + yoff;
		if (p_a != 0) {
			at.m_x = ((float*) &p_size)[0] * 0.5f + at.m_x;
			at.m_y = ext.m_y * 0.5f + y;
			m_sprite->SetPosition(*((sVec2*) &at));
			m_sprite->SetSize(*(sVec2*) &ext);
			m_sprite->SetTextureRect(tex);
			m_sprite->SetVisibility(1);
		} else {
			if (ext.m_x > ((float*) &p_size)[0]) {
				((float*) &p_size)[0] = ext.m_x;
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
			text->GetStringBounds(*((sVec2*) &lo), *((sVec2*) &hi));
			float width = hi.m_x - lo.m_x;
			if (width > ((float*) &p_size)[0]) {
				((float*) &p_size)[0] = width;
			}
			if (hi.m_y > top) {
				top = hi.m_y;
			}
		}
	}
	((float*) &p_size)[1] = top - ((float*) &p_pos)[1];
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
	if (m_nextActivePlayers) {
		Level(m_depth + 1).m_style = m_nextActivePlayers;
	} else {
		Level(m_depth + 1).m_style = m_activePlayers;
	}
	m_fadeMode = tMenuFadeModeFadeOut;
	m_timer = 0;
	m_depth++;
	m_target = p_screen;
	m_nextActivePlayers = 0;
}

// FUNCTION: LEGORACERS2 0x41dcc0
void cMenuManager::PopMenu(int p_flag, int p_count)
{
	if (m_depth >= p_count) {
		if (p_flag) {
			SaveMenuData();
		}
		m_fadeMode = tMenuFadeModeFadeOut;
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
void cMenuManager::StartMenu(eMenuType p_screen, eMenuControllers p_item)
{
	m_screen = tMenuTypeInvalid;
	m_menuHasStarted = 0;
	PushMenu(p_screen, p_item, 1);
}

// FUNCTION: LEGORACERS2 0x41dd80
void cMenuManager::StartNewRootMenu(eMenuType p_screen)
{
	RemoveMenu(1);
	ClearMenuStack();
	StartMenu(p_screen, tMenuControlSecondaries);
}

// FUNCTION: LEGORACERS2 0x41ddb0
void cMenuManager::RestartMenu(eMenuControllers p_flag, eMenuType p_screen)
{
	if (p_screen != tMenuTypeInvalid) {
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
	m_fadeMode = tMenuFadeModeFadeOut;
	m_timer = 0;
	if (m_depth > 0) {
		eMenuType screen = Level(m_depth).m_screen;
		m_target = screen;
		m_menuHasStarted = 0;
		return;
	}
	m_target = tMenuTypeInvalid;
	m_menuHasStarted = 0;
}

// FUNCTION: LEGORACERS2 0x41de40
int cMenuManager::CanCancelMenu()
{
	if (m_menuCancellable == 0 || m_depth < 2 || Level(m_depth).m_transient != 0) {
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
	m_fadeMode = tMenuFadeModeFadeOut;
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

	m_activePlayers = Level(m_depth).m_style;
	m_menuPos = *(sVec2*) &StandardMenuPos;
	if (p_screen >= tMenuRacePause && p_screen <= tMenuPauseQuitYesNo) {
		m_menuPos = *(sVec2*) &PauseMenuPos;
	}
	// The layout values are copied into locals (the screens below change some of them).
	float titleOffset = g_menuTitleOffset;
	float titleScale = g_unk0x5302a0;
	float titleGap = g_unk0x530298;
	float rowGap = g_unk0x530294;
	float tail = g_unk0x53029c;
	float hintScale = g_unk0x5302a4;
	float helpScale = g_unk0x5302a8;
	sVec2 helpPos = *(sVec2*) &DefaultHelpTextOutMenuPos;
	int rec[4];
	m_menuHasTab = 0;
	m_menuCancellable = 1;
	m_mouseActiveItem = -1;
	m_menuTransparent = 0;
	m_menuFlags = 0;
	for (i = 0; i < 5; i++) {
		m_greyedOutOptions[i] = 0;
	}
	m_deBounce = 1;
	switch (p_screen) {
	case tMenuFirstMenu:
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0x1de, 0, 0);
		m_texts[1]->SetText(0x1df, 0, 0);
		m_texts[2]->SetText(5, 0, 0);
		m_texts[3]->SetText(0x1e0, 0, 0);
		gpRaceData->m_adventureMode = 0;
		gpRaceData->m_gameType = tGameTypeInvalid;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(3);
		break;
	case tMenuMainMenu:
		m_menuTransparent = 1;
		style = 0;
		m_texts[6]->SetText(0x8c, 0, 0);
		m_texts[0]->SetText(0x64, 0, 0);
		m_texts[1]->SetText(0x65, 0, 0);
		m_texts[2]->SetText(0x11, 0, 0);
		m_texts[3]->SetText(0xf, 0, 0);
		m_texts[4]->SetText(0x66, 0, 0);
		m_texts[5]->SetText(0x34b, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_adventureMode = 0;
		gpRaceData->m_gameType = tGameTypeInvalid;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(3);
		gTheGameManager.m_pDemoManager->StartTimer();
		break;
	case tMenuOnePlayer:
		m_menuTransparent = 1;
		style = 0;
		m_texts[6]->SetText(0x64, 0, 0);
		m_texts[0]->SetText(0x67, 0, 0);
		m_texts[1]->SetText(0x68, 0, 0);
		m_texts[2]->SetText(0x69, 0, 0);
		m_texts[3]->SetText(0x6a, 0, 0);
		m_texts[4]->SetText(0x141, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_adventureMode = 0;
		gpRaceData->m_gameType = tGameTypeOnePlayer;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(1);
		break;
	case tMenuMultiPlayer:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x65, 0, 0);
		m_texts[0]->SetText(0x75, 0, 0);
		m_texts[1]->SetText(0x77, 0, 0);
		if (FE_NET->m_state != 7) {
			m_greyedOutOptions[1] = 1;
		}
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_gameType = tGameTypeInvalid;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(3);
		break;
	case tMenuBuilder:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x11, 0, 0);
		m_texts[0]->SetText(0x12, 0, 0);
		m_texts[1]->SetText(0x13, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		break;
	case tMenuGameOptions:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0xf, 0, 0);
		m_texts[0]->SetText(0x7b, 0, 0);
		m_texts[1]->SetText(0x7c, 0, 0);
		m_texts[2]->SetText(0x7a, 0, 0);
		if (cApplication::GetApp()->IsNTSCBuild() == 0) {
			m_texts[3]->SetText(0x23d, 0, 0);
		}
		m_texts[4]->SetText(10, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		break;
	case tMenuLoadSave:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x66, 0, 0);
		m_texts[0]->SetText(0x83, 0, 0);
		m_texts[1]->SetText(0x19, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		break;
	case tMenuChooseMCSlot: {
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText((m_loadSaveState == tMenuLoadSaveLoadingOptions || m_loadSaveState == tMenuLoadSaveLoadingAdventure) ? 0x83 : 0x19, 0, 0);
		m_texts[0]->SetText(0x31e, 0, 0);
		m_texts[0]->CatText((unsigned char*) "1", 1);
		m_texts[1]->SetText(0x31e, 0, 0);
		m_texts[1]->CatText((unsigned char*) "2", 1);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[(GetParentMenuType() == 6 || GetParentMenuType() == 0x19) ? 8 : 7]->SetText(0xa8, 0, 0);
		p_selected = gTheGameManager.m_pSecondaryManager->m_memoryCardSlot == 2;
		break;
	}
	case tMenuSound:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x7b, 0, 0);
		m_texts[0]->SetText(9, 0, 0);
		m_texts[1]->SetText(8, 0, 0);
		m_texts[2]->SetText(0x20c, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		break;
	case tMenuControls:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x7c, 0, 0);
		m_texts[0]->SetText(0xa9, 0, 0);
		m_texts[0]->CatText((unsigned char*) "1", 1);
		m_texts[1]->SetText(0xa9, 0, 0);
		m_texts[1]->CatText((unsigned char*) "2", 1);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		SetActivePlayers(3);
		break;
	case tMenuGraphics: {
		m_menuPos = sVec2(0.375f, 0.4f);
		rowGap = 0.12f;
		style = 0;
		m_texts[6]->SetText(0x7a, 0, 0);
		m_texts[0]->SetText(0x32c, 0, 0);
		m_texts[1]->SetText(0x32d, 0, 0);
		m_texts[2]->SetText(0x33f, 0, 0);
		m_texts[3]->SetText(0x80, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		sVec2 at = m_menuPos;
		at.m_x = FUN_00423540(titleScale, 1.0f) * 0.5f - 0.08f + at.m_x;
		at.m_y = at.m_y + titleGap + titleOffset + 0.06f;
		cSlider* slider = (cSlider*) GetMenuItem(3);
		if (slider != 0) {
			slider->Begin(0, &at, (float) (gpGameData->m_detailLevel - 1) * 0.11111111f, 0.11111111f, 0, 0x398,
				0x399, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) GetMenuItem(3);
		if (slider != 0) {
			slider->Begin(1, &at, (float) (gpGameData->m_imageQuality - 1) * 0.11111111f, 0.11111111f, 0, 0x20d,
				0x20f, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) GetMenuItem(3);
		if (slider != 0) {
			slider->Begin(2, &at, (float) (gpGameData->m_graphicsCompression - 1) * 0.25f, 0.25f, 0, 0x20d, 0x20f, 0.3f);
		}
		at.m_y = at.m_y + 0.12f;
		slider = (cSlider*) GetMenuItem(3);
		if (slider != 0) {
			static String24 s_modeNames[50];
			cSecondaryManager* flow = gTheGameManager.m_pSecondaryManager;
			int count = flow->m_numAvailableScreenReses;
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
				m_texts[3]->SetText(-1, 0, 0);
			}
		}
		break;
	}
	case tMenuLanguage: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0x23d, 0, 0);
		int back;
		if (GetRootMenuType() != tMenuLanguage) {
			back = 0xb2;
		} else {
			back = 0xb7;
		}
		m_texts[8]->SetText(back, 0, 0);
		cStringSelect* list = (cStringSelect*) GetMenuItem(9);
		if (list != 0) {
			const int* table = (cApplication::GetApp()->IsNTSCBuild() != 0) ? LanguageTableNTSC : LanguageTablePAL;
			int n = (cApplication::GetApp()->IsNTSCBuild() != 0) ? 1 : 8;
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
			list->Begin(0, sVec2(0.5f, 0.44f), ids, n, sel, 0, 1, 1.0f, -1.0f, 1);
		}
		break;
	}
	case tMenuCatchUp: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(10, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cOnOff* toggle = (cOnOff*) GetMenuItem(7);
		if (toggle != 0) {
			toggle->Begin(0, sVec2(0.5f, 0.44f), gpGameData->m_catchUp, 1, 1);
		}
		break;
	}
	case tMenuSFXAdjust: {
		m_menuPos = sVec2(0.5f, 0.44f);
		m_menuHasTab = 1;
		m_texts[0]->SetText(9, 0, 0);
		m_texts[8]->SetText(0x1c, 0, 0);
		cDial* volume = (cDial*) GetMenuItem(0);
		if (volume != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, at, gpGameData->m_sFXVolume, 2, 0);
		}
		break;
	}
	case tMenuMusicAdjust: {
		m_menuPos = sVec2(0.5f, 0.44f);
		m_menuHasTab = 1;
		m_texts[0]->SetText(8, 0, 0);
		m_texts[8]->SetText(0x1c, 0, 0);
		cDial* volume = (cDial*) GetMenuItem(0);
		if (volume != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, at, gpGameData->m_musicVolume, 1, 0);
		}
		break;
	}
	case tMenuSoundQuality: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0x20c, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cStringSelect* list = (cStringSelect*) GetMenuItem(9);
		if (list != 0) {
			int ids[3];
			ids[0] = 0x20d;
			ids[1] = 0x20e;
			ids[2] = 0x20f;
			list->Begin(0, sVec2(0.5f, 0.44f), ids, 3, gpGameData->m_soundQuality, 0, 1, 1.0f, -1.0f, 1);
		}
		break;
	}
	case tMenuConfigure:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0xaa, 0, 0);
		m_texts[0]->SetText(0x7d, 0, 0);
		m_texts[1]->SetText(0xab, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		break;
	case tMenuChooseButtons: {
		m_menuCancellable = 0;
		m_menuPos = sVec2(0.5f, 0.37f);
		m_texts[0]->SetText(0x7d, 0, 0);
		cControllerConfig* mode = (cControllerConfig*) GetMenuItem(0xd);
		if (mode != 0) {
			sVec2 at = m_menuPos;
			unsigned int player = ~(unsigned int) m_activePlayers & 1;
			at.m_y = at.m_y - 0.11f;
			mode->Begin(0, *((sVec2*) &at), player, gpGameData->m_controllerMappings[player], &gpGameData->m_controllerMappings[1 - player], 1);
		}
		break;
	}
	case tMenuVibration: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0xab, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cOnOff* toggle = (cOnOff*) GetMenuItem(7);
		if (toggle != 0) {
			toggle->Begin(0, sVec2(0.5f, 0.44f), gpGameData->m_rumbleOn[~(unsigned int) m_activePlayers & 1], 1, 1);
		}
		break;
	}
	case tMenuSplitScreen:
		m_menuTransparent = 1;
		style = 0;
		m_texts[6]->SetText(0x75, 0, 0);
		m_texts[0]->SetText(0x68, 0, 0);
		m_texts[1]->SetText(0x78, 0, 0);
		m_texts[2]->SetText(0x79, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_adventureMode = 0;
		gpRaceData->m_gameType = tGameTypeSplitScreen;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(3);
		break;
	case tMenuNetwork:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x77, 0, 0);
		m_texts[0]->SetText(0xb4, 0, 0);
		m_texts[1]->SetText(0xb3, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_gameType = tGameTypeNetwork;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		SetActivePlayers(1);
		FE_NET->NeitherServerNorClient();
		break;
	case tMenuHost:
		m_menuTransparent = 1;
		style = 0;
		m_texts[6]->SetText(0xb4, 0, 0);
		m_texts[0]->SetText(0x68, 0, 0);
		m_texts[1]->SetText(0x78, 0, 0);
		m_texts[2]->SetText(0x79, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		gpRaceData->m_gameType = tGameTypeNetwork;
		gpRaceData->m_raceType = tRaceTypeInvalid;
		break;
	case tMenuChooseSession:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0xf0, 0, 0);
		m_texts[0]->SetText((unsigned char*) "SESSION1", 0, 0);
		m_texts[1]->SetText((unsigned char*) "SESSION2", 0, 0);
		m_texts[2]->SetText((unsigned char*) "SESSION3", 0, 0);
		m_texts[3]->SetText((unsigned char*) "SESSION4", 0, 0);
		m_texts[4]->SetText((unsigned char*) "SESSION5", 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		SetUpNetworkSessionsMenu();
		FE_NET->StartClient();
		break;
	case tMenuLobby: {
		m_menuPos = sVec2(0.8f, 0.78f);
		m_menuCancellable = 0;
		style = 0;
		m_texts[6]->SetText(0xf1, 0, 0);
		if (FE_NET->m_mode == 1) {
			m_texts[0]->SetText(0xf2, 0, 0);
			m_texts[1]->SetText(0xf3, 0, 0);
		}
		m_texts[2]->SetText(0xf4, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		cLobbyDetailsDisplay* page = (cLobbyDetailsDisplay*) GetMenuItem(0xe);
		if (page != 0) {
			page->Begin(-1, sVec2(0.68f, 0.07f), 0);
			page->m_needsMenuBox = 1;
			page->m_needsTab = 1;
			page->m_separateFromMenu = 1;
		}
		page = (cLobbyDetailsDisplay*) GetMenuItem(0xe);
		if (page != 0) {
			page->Begin(-1, sVec2(0.07f, 0.84f), 1);
			page->m_needsMenuBox = 1;
			page->m_separateFromMenu = 1;
		}
		page = (cLobbyDetailsDisplay*) GetMenuItem(0xe);
		if (page != 0) {
			page->Begin(-1, sVec2(0.07f, 0.22f), 2);
			page->m_needsMenuBox = 1;
			page->m_separateFromMenu = 1;
		}
		break;
	}
	case tMenuChooseP1OrP2:
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[6]->SetText(0x11, 0, 0);
		m_texts[0]->SetText(0xa9, 0, 0);
		m_texts[0]->CatText((unsigned char*) "1", 1);
		m_texts[1]->SetText(0xa9, 0, 0);
		m_texts[1]->CatText((unsigned char*) "2", 1);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		SetActivePlayers(3);
		break;
	case tMenuAdventure:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 0;
		m_texts[6]->SetText(0x67, 0, 0);
		m_texts[0]->SetText(0xac, 0, 0);
		m_texts[1]->SetText(0x340, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		if (*(int*) &gTheGameManager.m_pStoryManager->m_backup != 1) {
			m_greyedOutOptions[1] = 1;
		}
		break;
	case tMenuLeague: {
		m_menuPos = sVec2(0.32f, 0.5f);
		m_menuHasTab = 1;
		style = 0;
		m_texts[6]->SetText(0x78, 0, 0);
		m_texts[0]->SetText(0xf2, 0, 0);
		m_texts[1]->SetText(0x11a, 0, 0);
		m_texts[2]->SetText(0x11b, 0, 0);
		m_texts[3]->SetText(0x72, 0, 0);
		m_texts[4]->SetText(0x11c, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		if (gpRaceData->m_numLeagueRaces == 0) {
			m_greyedOutOptions[0] = 1;
			m_greyedOutOptions[2] = 1;
			m_greyedOutOptions[3] = 1;
			p_selected = 1;
		} else if (gpRaceData->m_numLeagueRaces >= 10) {
			m_greyedOutOptions[1] = 1;
			m_greyedOutOptions[4] = 1;
			p_selected = 0;
		}
		cLeagueTracks* page = (cLeagueTracks*) GetMenuItem(0x11);
		if (page != 0) {
			page->Begin(-1, sVec2(0.73f, 0.35f), 1);
			page->m_separateFromMenu = 1;
		}
		break;
	}
	case tMenuChooseWorld: {
		m_menuTransparent = 1;
		style = 0;
		m_texts[6]->SetText(0x6b, 0, 0);
		m_texts[0]->SetText(0x84, 0, 0);
		m_texts[1]->SetText(0x86, 0, 0);
		m_texts[2]->SetText(0x87, 0, 0);
		m_texts[3]->SetText(0x85, 0, 0);
		m_texts[4]->SetText(0x88, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		for (i = 0; i < 5; i++) {
			if (gpGameData->m_trackLockData.IsControllerActive(i) == 0) {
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
				m_greyedOutOptions[slot] = 1;
			}
		}
		unsigned int choice;
		switch (gpGameData->m_lastSelectedWorld) {
		case tWorldArctic:
			choice = 3;
			break;
		case tWorldDino:
			choice = 1;
			break;
		case tWorldMars:
			choice = 2;
			break;
		case tWorldXalax:
			choice = 4;
			break;
		default:
			choice = 0;
			break;
		}
		if (m_greyedOutOptions[choice] == 0) {
			p_selected = choice;
		}
		break;
	}
	case tMenuChooseTrack: {
		m_menuPos = sVec2(0.42f, 0.5f);
		m_menuHasTab = 1;
		int car = gpRaceData->m_worldID;
		if (gpRaceData->m_raceType == tRaceTypeLeague) {
			car = gpRaceData->m_leagueWorldIDs[gpRaceData->m_currLeagueRace];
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
		if (gpRaceData->m_raceType == tRaceTypeInvalid) {
			title = 0x69;
		}
		style = 0;
		m_texts[6]->SetText(title, 0, 0);
		for (i = 0; i < count; i++) {
			m_texts[i]->SetText(base + i, 0, 0);
		}
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		for (i = 0; i < count; i++) {
			if (gpGameData->m_trackLockData.IsTrackUnlocked(car, i + 1) == 0) {
				m_greyedOutOptions[i] = 1;
			}
		}
		int chosen = gpGameData->m_lastSelectedTrack[car] - 1;
		if (m_greyedOutOptions[chosen] == 0) {
			p_selected = chosen;
		}
		break;
	}
	case tMenuChooseNumberOfLaps: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0xb, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cNumberSelect* number = (cNumberSelect*) GetMenuItem(8);
		if (number != 0) {
			int car;
			int level;
			sRaceData* state = gpRaceData;
			if (state->m_raceType == tRaceTypeLeague) {
				car = state->m_leagueWorldIDs[state->m_currLeagueRace];
				level = state->m_leagueTrackIDs[state->m_currLeagueRace];
			} else {
				car = state->m_worldID;
				level = state->m_trackID;
			}
			int laps = gpGameData->m_numberOfLapsPerTrack[level + car * 5 - 1];
			number->Begin(0, sVec2(0.5f, 0.44f), laps, 1, 5, 1);
		}
		break;
	}
	case tMenuChooseBonusGame:
		m_menuPos = sVec2(0.5f, 0.5f);
		m_menuHasTab = 1;
		style = 0;
		m_texts[6]->SetText(0xb0, 0, 0);
		m_texts[0]->SetText(0xad, 0, 0);
		m_texts[1]->SetText(0xae, 0, 0);
		m_texts[5]->SetText(6, 0, 0);
		m_texts[8]->SetText(0xa8, 0, 0);
		for (i = 0; i < 2; i++) {
			if (gpGameData->m_trackLockData.IsBonusUnlocked(gpRaceData->m_worldID, i) == 0) {
				m_greyedOutOptions[i] = 1;
			}
		}
		break;
	case tMenuEnterName: {
		m_menuCancellable = 0;
		m_menuPos = sVec2(0.5f, 0.36f);
		m_texts[0]->SetText(0xb6, 0, 0);
		m_texts[8]->SetText(0xb1, 0, 0);
		sPageFlag* flag = (sPageFlag*) GetMenuItem(0xc);
		if (flag != 0) {
			flag->Begin(0, sVec2(0.5f, 0.25f),
				gpGameData->m_playerName[~(unsigned int) m_activePlayers & 1].m_chars, 1);
		}
		break;
	}
	case tMenuChooseRacer: {
		m_menuPos = sVec2(0.5f, 0.36f);
		m_texts[0]->SetText(0x6e, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cMiniFigSelect* choice = (cMiniFigSelect*) GetMenuItem(10);
		if (choice != 0) {
			choice->Begin(0, *((sVec2*) &sVec2(0.5f, 0.3f)), 1.0f, 0, 1, 1);
			choice->m_needsMenuBox = 1;
			int* db = (int*) gTheGameManager.m_pBodypartManager;
			int windowStart0 = db[0x458 / 4] - 8;
			int windowStart1 = db[0x470 / 4] - 8;
			int windowStart2 = db[0x460 / 4] - 8;
			int windowStart3 = db[0x468 / 4] - 8;
			for (int j = 0; j < 8; j++) {
				rec[0] = windowStart0 + j;
				rec[1] = windowStart1 + j;
				rec[2] = windowStart2 + j;
				rec[3] = windowStart3 + j;
				choice->AddMiniFig(*((sCharacterInfo*) rec));
			}
			for (int k = 0; k < 2; k++) {
				choice->AddMiniFig(*(sCharacterInfo*) &gpGameData->m_storedCharacters[k]);
			}
			choice->SetCurrMiniFig(gpGameData->m_lastSelectedCharacter[~m_activePlayers & 1]);
		}
		break;
	}
	case tMenuChooseCar: {
		m_menuPos = sVec2(0.5f, 0.36f);
		m_texts[0]->SetText(0x6d, 0, 0);
		m_texts[8]->SetText(0xb2, 0, 0);
		cCarSelect* blob = (cCarSelect*) GetMenuItem(0xb);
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
			if (gpRaceData->m_raceType == tRaceTypeBonusGame && gpRaceData->m_worldID == tWorldSandyBay) {
				ids[0] = 0x2d;
				counts[0] = 1;
				withExtras = 0;
				first = 1;
			} else {
				ids[0] = FirstCarsPerWorld[0];
				counts[0] = NumCarsPerWorld[0];
				ids[1] = FirstCarsPerWorld[2];
				counts[1] = NumCarsPerWorld[2];
				ids[2] = FirstCarsPerWorld[3];
				counts[2] = NumCarsPerWorld[3];
				ids[3] = FirstCarsPerWorld[1];
				counts[3] = NumCarsPerWorld[1];
				ids[4] = FirstCarsPerWorld[4];
				counts[4] = NumCarsPerWorld[4];
			}
			blob->Begin(0, *((sVec2*) &sVec2(0.5f, 0.3f)), 1.0f, first, 1, 1);
			blob->m_needsMenuBox = 1;
			for (i = 0; i < 5; i++) {
				sBrickCreationWrapper** model = gTheGameManager.m_pSecondaryManager->m_pCarCreationData + ids[i];
				int n = counts[i];
				if (n > 0) {
					total += n;
					do {
						blob->AddCar((sCarBrickData*) *model);
						model++;
						n--;
					} while (n != 0);
				}
			}
			if (withExtras != 0) {
				sBrickCreationWrapper* rec = gpGameData->m_garageCars;
				total += 0x28;
				for (int n = 0x28; n != 0; n--) {
					blob->AddCar((sCarBrickData*) rec);
					rec++;
				}
				cCarLockData* flags = &gpGameData->m_carLockData;
				sBrickCreationWrapper** table = gTheGameManager.m_pSecondaryManager->m_pCarCreationData;
				for (i = 0; i < NumUnlockableCars; i++) {
					int id = UnlockableCars[i];
					if (flags->IsCarUnlocked(id) != 0) {
						blob->AddCar((sCarBrickData*) table[id]);
						total++;
					}
				}
			}
			int sel = gpGameData->m_lastSelectedCar[~m_activePlayers & 1];
			if (sel >= total) {
				sel = 0;
			}
			blob->SetCurrCar(sel);
		}
		break;
	}
	case tMenuConfirm: {
		m_menuPos = sVec2(0.4f, 0.36f);
		if (gpRaceData->m_gameType != tGameTypeNetwork || FE_NET->m_mode != 2) {
			m_menuHasTab = 1;
		}
		unsigned int who = ~m_activePlayers & 1;
		m_texts[0]->SetText(gpGameData->m_playerName[who].m_chars, 0, 0);
		m_texts[8]->SetText(0xb7, 0, 0);
		sInitRacerData* player = &gpRaceData->m_racerData[who];
		cMiniFigSelect* choice = (cMiniFigSelect*) GetMenuItem(10);
		if (choice != 0) {
			sVec2 at = m_menuPos;
			at.m_x = at.m_x + 0.125f;
			at.m_y = at.m_y + 0.09f;
			choice->Begin(-1, *((sVec2*) &at), 0.5f, 1, 0, 1);
			choice->AddMiniFig(*((sCharacterInfo*) &player->m_character));
			choice->SetCurrMiniFig(0);
			choice->m_needsMenuBox = 1;
		}
		cCarSelect* blob = (cCarSelect*) GetMenuItem(0xb);
		if (blob != 0) {
			sVec2 at = m_menuPos;
			at.m_x = at.m_x - 0.1f;
			at.m_y = at.m_y - 0.06f;
			blob->Begin(-1, *((sVec2*) &at), 0.5f, 1, 1, 1);
			blob->AddCar((sCarBrickData*) &player->m_bricks);
			blob->SetCurrCar(0);
			blob->m_needsMenuBox = 1;
		}
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at(0.5f, m_menuPos.m_y + 0.44f);
			ch->Begin(0, at, 1, -1, -1, 0xb8, -1, 0.8f, 0, 1);
			ch->m_needsMenuBox = 1;
			ch->m_separateFromMenu = 1;
		}
		break;
	}
	case tMenuRacePause: {
		style = 1;
		m_texts[6]->SetText(0x16, 0, 0);
		m_texts[0]->SetText(0x17, 0, 0);
		m_texts[1]->SetText(0x18, 0, 0);
		m_texts[2]->SetText(8, 0, 0);
		m_texts[3]->SetText(9, 0, 0);
		if (gpRaceData->m_adventureMode != 0 && gpRaceData->m_raceType == tRaceTypeFoyer) {
			m_texts[4]->SetText(0x19, 0, 0);
		}
		int id = 0x239;
		if (gpRaceData->m_raceType == tRaceTypeBattle) {
			id = 0x33c;
		} else if (gpRaceData->m_raceType == tRaceTypeBonusGame) {
			id = 0x33b;
		} else if (gpRaceData->m_raceType == tRaceTypeLeague) {
			id = 0x3a3;
		}
		m_texts[5]->SetText(id, 0, 0);
		break;
	}
	case tMenuFoyerPause: {
		style = 1;
		m_texts[6]->SetText(0x16, 0, 0);
		m_texts[0]->SetText(0x17, 0, 0);
		m_texts[1]->SetText(8, 0, 0);
		m_texts[2]->SetText(9, 0, 0);
		m_texts[3]->SetText(0x19, 0, 0);
		int id;
		if (gTheGameManager.m_pFoyerManager->m_unk0xe4 != 0) {
			id = 0x247;
		} else {
			id = 0x23a;
		}
		m_texts[5]->SetText(id, 0, 0);
		break;
	}
	case tMenuPauseRestartYesNo: {
		style = 1;
		m_texts[6]->SetText(0x16, 0, 0);
		m_texts[0]->SetText(0x18, 0, 0);
		m_texts[7]->SetText(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset + 0.04f;
			ch->Begin(0, at, 0, -1, -1, 0x1b, -1, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case tMenuPauseMusicAdjust: {
		style = 1;
		m_texts[6]->SetText(0x16, 0, 0);
		m_texts[0]->SetText(8, 0, 0);
		m_texts[7]->SetText(0x1c, 0, 0);
		cDial* volume = (cDial*) GetMenuItem(0);
		if (volume != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, at, gpGameData->m_musicVolume, 1, 0);
			sPoint2 lo = volume->m_boundsMin;
			sPoint2 hi = volume->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.03f;
		}
		break;
	}
	case tMenuPauseSFXAdjust: {
		style = 1;
		m_texts[6]->SetText(0x16, 0, 0);
		m_texts[0]->SetText(9, 0, 0);
		m_texts[7]->SetText(0x1c, 0, 0);
		cDial* volume = (cDial*) GetMenuItem(0);
		if (volume != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset;
			volume->Begin(0, at, gpGameData->m_sFXVolume, 2, 0);
			sPoint2 lo = volume->m_boundsMin;
			sPoint2 hi = volume->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.03f;
		}
		break;
	}
	case tMenuPauseQuitYesNo: {
		int id = 0x239;
		if (gPauseMode.m_paused != 0) {
			style = 1;
			m_texts[6]->SetText(0x16, 0, 0);
			switch (gpRaceData->m_raceType) {
			case tRaceTypeFoyer:
				id = gTheGameManager.m_pFoyerManager->m_unk0xe4 != 0 ? 0x247 : 0x23a;
				break;
			case tRaceTypeBattle:
				id = 0x33c;
				break;
			case tRaceTypeBonusGame:
				id = 0x33b;
				break;
			case tRaceTypeLeague:
				id = 0x3a3;
				break;
			}
		} else if (gpRaceData->m_adventureMode != 0) {
			id = 0x23a;
		}
		m_texts[0]->SetText(id, 0, 0);
		m_texts[7]->SetText(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at = m_menuPos;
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
			ch->Begin(0, at, 0, -1, -1, entry, noEntry, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case tMenuLoadSaveYesNo: {
		if (GetRootMenuType() == tMenuSparkyFoyer) {
			m_menuPos = *(sVec2*) &SparkyFoyerMenuPos;
		} else {
			m_menuPos = sVec2(0.5f, 0.45f);
		}
		int id;
		if (m_loadSaveState == tMenuLoadSaveLoadingAdventure) {
			id = 0x340;
		} else {
			id = m_loadSaveState != tMenuLoadSaveLoadingOptions ? 0x19 : 0x83;
		}
		m_texts[0]->SetText(id, 0, 0);
		int row;
		if (gTheGameManager.m_gameState != tGSSecondaries) {
			row = 7;
		} else {
			row = 8;
		}
		m_texts[row]->SetText(0x1c, 0, 0);
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + rowGap + titleGap + titleOffset + 0.06f;
			ch->Begin(0, at, 0, -1, -1, 0x1b, -1, 0.8f, 0, 1);
			sPoint2 lo = ch->m_boundsMin;
			sPoint2 hi = ch->m_boundsMax;
			tail = hi.m_y - lo.m_y + 0.08f;
		}
		break;
	}
	case tMenuBootLoadGame: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0x83, 0, 0);
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + titleGap + titleOffset + 0.08f;
			ch->Begin(0, at, 0, -1, -1, -1, -1, 0.8f, 0, 1);
		}
		break;
	}
	case tMenuPostRace: {
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 1;
		int title = 99;
		if (gpRaceData->m_raceType == tRaceTypeBonusGame) {
			title = 0x39a;
		} else if (gpRaceData->m_raceType == tRaceTypeBattle) {
			title = 0x39b;
		}
		m_texts[6]->SetText(title, 0, 0);
		if (gpRaceData->m_adventureMode != 0) {
			m_texts[0]->SetText(0x14c, 0, 0);
			if (gpRaceData->m_worldID != tWorldSandyBay) {
				m_texts[3]->SetText(0x23b, 0, 0);
			}
		}
		if (gpRaceData->m_raceType == tRaceTypeLeague) {
			if (gpRaceData->m_currLeagueRace < gpRaceData->m_numLeagueRaces) {
				m_texts[0]->SetText(0x13f, 0, 0);
			}
			cPostRaceInfo* page = (cPostRaceInfo*) GetMenuItem(2);
			if (page != 0) {
				sVec2 at = m_menuPos;
				at.m_y = rowGap * 3.0f + at.m_y + titleGap + titleOffset + 0.1f;
				page->Begin(-1, at);
				page->m_needsMenuBox = 1;
				page->m_separateFromMenu = 1;
			}
		} else {
			// cmp 2 / jne, then a sub 3 / je / dec chain whose three arms are identical (orig 0x420643).
			switch (gpRaceData->m_raceType) {
			case tRaceTypeBattle:
				m_texts[1]->SetText(0x238, 0, 0);
				break;
			case tRaceTypeBonusGame:
				m_texts[1]->SetText(0x238, 0, 0);
				break;
			default:
				m_texts[1]->SetText(0x238, 0, 0);
				break;
			}
		}
		if (gpRaceData->m_raceType != tRaceTypeBattle && gpRaceData->m_raceType != tRaceTypeBonusGame && gpRaceData->m_gameType != tGameTypeNetwork &&
			gpControlInterface->ReplayAllowed() != 0) {
			m_texts[2]->SetText(0x62, 0, 0);
		}
		int id = 7;
		if (gpRaceData->m_adventureMode != 0) {
			id = 0x23a;
		} else if (gpRaceData->m_raceType == tRaceTypeBonusGame) {
			id = 0x33b;
		}
		m_texts[5]->SetText(id, 0, 0);
		break;
	}
	case tMenuSparkyFoyer:
		m_menuPos = *(sVec2*) &SparkyFoyerMenuPos;
		m_texts[0]->SetText(0x17, 0, 0);
		m_texts[1]->SetText(0x19, 0, 0);
		m_texts[2]->SetText(0x23b, 0, 0);
		break;
	case tMenuSparkySaveGame: {
		m_menuPos = sVec2(0.5f, 0.5f);
		m_texts[0]->SetText(0x19, 0, 0);
		cYesNo* ch = (cYesNo*) GetMenuItem(1);
		if (ch != 0) {
			sVec2 at = m_menuPos;
			at.m_y = at.m_y + titleGap + titleOffset + 0.06f;
			ch->Begin(0, at, 0, -1, -1, -1, -1, 0.8f, 0, 1);
		}
		break;
	}
	case tMenuJumpPoint:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 1;
		m_texts[6]->SetText(0x14e, 0, 0);
		m_texts[0]->SetText(0x86, 0, 0);
		m_texts[1]->SetText(0x87, 0, 0);
		m_texts[2]->SetText(0x85, 0, 0);
		m_texts[3]->SetText(0x88, 0, 0);
		break;
	case tMenuBonusAward:
		m_menuPos = sVec2(0.5f, 0.5f);
		style = 1;
		m_texts[6]->SetText(0x1da, 0, 0);
		m_texts[0]->SetText(0x1db, 0, 0);
		m_texts[1]->SetText(0x1dc, 0, 0);
		m_texts[2]->SetText(0x1dd, 0, 0);
		break;
	}
	FindNumMenuOptions();
	for (i = 0; i < 5; i++) {
		if (m_greyedOutOptions[i] != 0) {
			m_texts[i]->SetColour(*(const cBGRA*) &GreyedOutColour);
		} else {
			cBGRA white(0xffffffffu);
			m_texts[i]->SetColour(white);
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
	sVec2 pos = m_menuPos;
	pos.m_y = pos.m_y + titleOffset;
	m_texts[6]->SetScale(titleScale);
	m_texts[6]->SetPosition(pos, 1);
	if (style >= 0) {
		m_texts[6]->SetColour(*(const cBGRA*) &MenuTitleColours.m_v[style]);
	}
	pos.m_y = pos.m_y + titleGap;
	for (i = 0; i < 5; i++) {
		if (m_texts[i]->m_text[0] != 0) {
			m_texts[i]->SetPosition(pos, 1);
			pos.m_y = pos.m_y + rowGap;
		}
	}
	m_texts[5]->SetPosition(pos, 1);
	pos.m_y = pos.m_y + tail;
	m_texts[7]->SetScale(hintScale);
	m_texts[7]->SetPosition(pos, 1);
	m_texts[8]->SetScale(helpScale);
	m_texts[8]->SetPosition(helpPos, 1);
	FindMenuBounds();
	UpdateMenuTab(1);
}

// FUNCTION: LEGORACERS2 0x420be0
void cMenuManager::RemoveMenu(int p_flag)
{
	if (p_flag) {
		SaveMenuData();
	} else {
		int screen = m_screen;
		if (screen == tMenuSFXAdjust || screen == tMenuMusicAdjust || screen == tMenuPauseSFXAdjust || screen == tMenuPauseMusicAdjust) {
			gTheGameManager.m_pSecondaryManager->SetSoundSettings();
		}
	}

	int i;
	for (i = 0; i < 14; i++) {
		HighlightItem(i, 0);
	}
	for (i = 0; i < 14; i++) {
		m_texts[i]->SetText(-1, 0, 0);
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
cMenuItem* cMenuManager::GetMenuItem(int p_screen)
{
	int count;
	switch (p_screen) {
	case tMenuMultiPlayer:
		count = 4;
		break;
	case tMenuMusicAdjust:
		count = 3;
		break;
	// original: one case per screen. The direct jump table proves it: VC6 builds the two-level byte table when
	// 4 x (case ranges) + ~13 <= 3 x (table size); 18 entries need >= 11 ranges (fxr1, notes/workers/fxr1.md).
	case tMenuFirstMenu:
		count = 1;
		break;
	case tMenuMainMenu:
		count = 1;
		break;
	case tMenuOnePlayer:
		count = 1;
		break;
	case tMenuChooseMCSlot:
		count = 1;
		break;
	case tMenuSound:
		count = 1;
		break;
	case tMenuControls:
		count = 1;
		break;
	case tMenuGraphics:
		count = 1;
		break;
	case tMenuLanguage:
		count = 1;
		break;
	case tMenuCatchUp:
		count = 1;
		break;
	case tMenuSFXAdjust:
		count = 1;
		break;
	case tMenuChooseButtons:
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
	cDemoManager* demos = (cDemoManager*) gTheGameManager.m_pSecondaryManager->m_pControls;
	int item = Selected(m_depth);
	cNetworkControl* net;
	switch (Level(m_depth).m_screen) {
	case tMenuFirstMenu:
		switch (item) {
		case eFirstMenuItem_Slot0:
			break;
		case eFirstMenuItem_Slot1:
			break;
		case eFirstMenuItem_Slot2:
			break;
		case eFirstMenuItem_Slot3:
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuMainMenu:
		switch (item) {
		case eMainMenuItem_OnePlayer:
			if (demos->StateMenu(1) != 0) {
				PushMenu(tMenuOnePlayer, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eMainMenuItem_SplitScreen:
			if (demos->StateMenu(3) != 0) {
				PushMenu(tMenuSplitScreen, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eMainMenuItem_ChooseP1OrP2:
			PushMenu(tMenuChooseP1OrP2, tMenuControlSameAsParent, 0);
			break;
		case eMainMenuItem_GameOptions:
			PushMenu(tMenuGameOptions, tMenuControlSameAsParent, 0);
			break;
		case eMainMenuItem_LoadSave:
			PushMenu(tMenuLoadSave, tMenuControlSameAsParent, 0);
			break;
		case eMainMenuItem_QuitGame:
			m_yesNoSubMenuCurrTask = tYesNoSubMenuTaskQuitGame;
			StartYesNoSubMenu(sVec2(0.5f, 0.5f), 0, -1, -1, 0x348, 0x1b);
			break;
		default:
			result = 0;
			break;
		}
		gTheGameManager.m_pDemoManager->Sleep();
		break;
	case tMenuOnePlayer:
		switch (item) {
		case eOnePlayerItem_Adventure:
			gpRaceData->m_adventureMode = 1;
			PushMenu(tMenuAdventure, tMenuControlSameAsParent, 0);
			break;
		case eOnePlayerItem_Arcade:
			gpRaceData->m_raceType = tRaceTypeArcade;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eOnePlayerItem_NoRaceType:
			gpRaceData->m_raceType = tRaceTypeInvalid;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eOnePlayerItem_TimeAttack:
			gpRaceData->m_raceType = tRaceTypeTimeAttack;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eOnePlayerItem_BonusGame:
			gpRaceData->m_raceType = tRaceTypeBonusGame;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eOnePlayerItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuMultiPlayer:
		switch (item) {
		case eMultiPlayerItem_SplitScreen:
			PushMenu(tMenuSplitScreen, tMenuControlSameAsParent, 0);
			break;
		case eMultiPlayerItem_Network:
			PushMenu(tMenuNetwork, tMenuControlSameAsParent, 0);
			break;
		case eMultiPlayerItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuBuilder:
		switch (item) {
		case eBuilderItem_CharacterBuilder:
			FinishMenu(0);
			m_menuReturnVal = tMenuReturnCharacterBuilder;
			break;
		case eBuilderItem_ChooseWorld:
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eBuilderItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuGameOptions:
		switch (item) {
		case eGameOptionsItem_Sound:
			PushMenu(tMenuSound, tMenuControlSameAsParent, 0);
			break;
		case eGameOptionsItem_Controls:
			PushMenu(tMenuControls, tMenuControlSameAsParent, 0);
			break;
		case eGameOptionsItem_Graphics:
			PushMenu(tMenuGraphics, tMenuControlSameAsParent, 0);
			break;
		case eGameOptionsItem_Language:
			PushMenu(tMenuLanguage, tMenuControlSameAsParent, 0);
			break;
		case eGameOptionsItem_CatchUp:
			PushMenu(tMenuCatchUp, tMenuControlSameAsParent, 0);
			break;
		case eGameOptionsItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuLoadSave:
		switch (item) {
		case eLoadSaveItem_Load:
			m_loadSaveState = tMenuLoadSaveLoadingOptions;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eLoadSaveItem_Save:
			m_loadSaveState = tMenuLoadSaveSavingOptions;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eLoadSaveItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseMCSlot:
		switch (item) {
		case eChooseMCSlotItem_Slot1:
		case eChooseMCSlotItem_Slot2:
			gTheGameManager.m_pSecondaryManager->SetScreenResolution(item + 1);
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eChooseMCSlotItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuSound:
		switch (item) {
		case eSoundItem_SFXAdjust:
			PushMenu(tMenuSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case eSoundItem_MusicAdjust:
			PushMenu(tMenuMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case eSoundItem_SoundQuality:
			PushMenu(tMenuSoundQuality, tMenuControlSameAsParent, 0);
			break;
		case eSoundItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuControls:
		switch (item) {
		case eControlsItem_Player1:
		case eControlsItem_Player2:
			if (demos->StateMenu(item + 1) != 0) {
				m_nextActivePlayers = item + 1;
				PushMenu(tMenuChooseButtons, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eControlsItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuGraphics:
		switch (item) {
		case eGraphicsItem_Option0:
		case eGraphicsItem_Option1:
		case eGraphicsItem_Option2:
		case eGraphicsItem_Option3:
			result = 0;
			break;
		case eGraphicsItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuLanguage:
		if (item == eLanguageItem_Language) {
			if (GetRootMenuType() == tMenuLanguage) {
				StartNewRootMenu(tMenuMainMenu);
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuConfigure:
		switch (item) {
		case eConfigureItem_ChooseButtons:
			PushMenu(tMenuChooseButtons, tMenuControlSameAsParent, 0);
			break;
		case eConfigureItem_Vibration:
			PushMenu(tMenuVibration, tMenuControlSameAsParent, 0);
			break;
		case eConfigureItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseButtons:
		if (item == eChooseButtonsItem_Confirm
			&& GetControllerConfigMapping(0, gpGameData->m_controllerMappings[~(unsigned int) m_activePlayers & 1]) != 0) {
			PopMenu(1, 1);
		} else {
			result = 0;
		}
		break;
	case tMenuSplitScreen:
		switch (item) {
		case eSplitScreenItem_Adventure:
			gpRaceData->m_adventureMode = 1;
			PushMenu(tMenuAdventure, tMenuControlSameAsParent, 0);
			break;
		case eSplitScreenItem_Arcade:
			gpRaceData->m_raceType = tRaceTypeArcade;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eSplitScreenItem_League:
			if (demos->StateMenu(1) != 0) {
				gpRaceData->m_raceType = tRaceTypeLeague;
				m_nextActivePlayers = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
				gpRaceData->m_numLeagueRaces = 0;
				gpRaceData->m_currLeagueRace = 0;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eSplitScreenItem_BonusGame:
			gpRaceData->m_raceType = tRaceTypeBonusGame;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eSplitScreenItem_Battle:
			gpRaceData->m_raceType = tRaceTypeBattle;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eSplitScreenItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuNetwork:
		switch (item) {
		case eNetworkItem_Host:
			PushMenu(tMenuHost, tMenuControlSameAsParent, 0);
			net = FE_NET;
			net->m_mode = 1;
			net->m_serverState = 0;
			break;
		case eNetworkItem_Join:
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			net = FE_NET;
			net->m_mode = 2;
			net->m_clientState = 0;
			break;
		case eNetworkItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuHost:
		switch (item) {
		case eHostItem_Arcade:
			gpRaceData->m_raceType = tRaceTypeArcade;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eHostItem_League:
			gpRaceData->m_raceType = tRaceTypeLeague;
			m_nextActivePlayers = 1;
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			break;
		case eHostItem_Battle:
			gpRaceData->m_raceType = tRaceTypeBattle;
			PushMenu(tMenuChooseWorld, tMenuControlSameAsParent, 0);
			break;
		case eHostItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseSession:
		switch (item) {
		case eChooseSessionItem_Session0:
		case eChooseSessionItem_Session1:
		case eChooseSessionItem_Session2:
		case eChooseSessionItem_Session3:
		case eChooseSessionItem_Session4:
			if (FE_NET->ConnectToServer(item) != 0) {
				PushMenu(tMenuLobby, tMenuControlSameAsParent, 0);
			}
			break;
		case eChooseSessionItem_Back:
			FE_NET->SendPingResponse();
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseP1OrP2:
		switch (item) {
		case eChooseP1OrP2Item_Player1:
		case eChooseP1OrP2Item_Player2:
			if (demos->StateMenu(item + 1) != 0) {
				m_nextActivePlayers = item + 1;
				PushMenu(tMenuBuilder, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eChooseP1OrP2Item_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuLobby:
		if ((FE_NET->m_serverState == 2 || FE_NET->m_clientState == 4) && FE_NET->m_unk0x2a84 != 0) {
			break;
		}
		switch (item) {
		case eLobbyItem_StartRace:
			FE_NET->ServerStartingPreRace();
			break;
		case eLobbyItem_Ready: {
			int off = ((sFeObj549fbc*) gpNetworkManager)->IsServerReady() == 0;
			((sFeObj549fbc*) gpNetworkManager)->ServerIsReady(off);
			if (off != 0) {
				m_texts[1]->SetText(0xf3, 0x41, 0);
			} else {
				m_texts[1]->SetText(0x10b, 0x41, 0);
			}
			break;
		}
		case eLobbyItem_Option2:
			FE_NET->m_unk0x2a84 = 1;
			SetControlsActive(0);
			break;
		case eLobbyItem_Back:
			if (FE_NET->m_mode == 1) {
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
	case tMenuAdventure:
		switch (item) {
		case eAdventureItem_NewGame:
			gTheGameManager.m_pStoryManager->ResetStoryData();
			PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			break;
		case eAdventureItem_Continue:
			m_yesNoSubMenuCurrTask = tYesNoSubMenuTaskContinueAdventure;
			StartYesNoSubMenu(sVec2(0.5f, 0.55f), 0, -1, -1, 0x1b, -1);
			break;
		case eAdventureItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuLeague:
		switch (item) {
		case eLeagueItem_Start:
			if (demos->StateMenu(3) != 0) {
				m_yesNoSubMenuCurrTask = tYesNoSubMenuTaskLeagueConfirm;
				StartYesNoSubMenu(sVec2(0.5f, 0.5f), 1, -1, -1, 0x1b, -1);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eLeagueItem_AddTrack:
			if (gpRaceData->m_numLeagueRaces < 10) {
				gpRaceData->m_currLeagueRace = gpRaceData->m_numLeagueRaces;
				PushMenu(tMenuChooseWorld, tMenuControlSecondaries, 0);
			}
			break;
		case eLeagueItem_RemoveTrack:
			if (gpRaceData->m_numLeagueRaces > 0) {
				cLeagueTracks* list = (cLeagueTracks*) pMenuItems[17];
				if ((m_menuFlags & 1) != 0) {
					int slot = list->m_selected;
					gpRaceData->m_numLeagueRaces = gpRaceData->m_numLeagueRaces - 1;
					while (slot < gpRaceData->m_numLeagueRaces) {
						gpRaceData->m_leagueWorldIDs[slot] = gpRaceData->m_leagueWorldIDs[slot + 1];
						gpRaceData->m_leagueTrackIDs[slot] = gpRaceData->m_leagueTrackIDs[slot + 1];
						gpRaceData->m_leagueNumLaps[slot] = gpRaceData->m_leagueNumLaps[slot + 1];
						slot++;
					}
					int changed;
					((cLeagueTracks*) pMenuItems[17])->Update(changed, sFeInputClear());
				} else {
					list->SetControlsActive(1);
					SetControlsActive(0);
				}
			}
			if (gpRaceData->m_numLeagueRaces == 0) {
				Selected(m_depth) = 1;
				HighlightItem(2, 0);
				HighlightItem(1, 1);
				m_greyedOutOptions[0] = 1;
				m_texts[0]->SetColour(*(const cBGRA*) &GreyedOutColour);
				m_greyedOutOptions[2] = 1;
				m_texts[2]->SetColour(*(const cBGRA*) &GreyedOutColour);
				m_greyedOutOptions[3] = 1;
				m_texts[3]->SetColour(*(const cBGRA*) &GreyedOutColour);
			} else {
				m_greyedOutOptions[1] = 0;
				m_texts[1]->SetColour(cBGRA(0xffffffffu));
				m_greyedOutOptions[4] = 0;
				m_texts[4]->SetColour(cBGRA(0xffffffffu));
			}
			break;
		case eLeagueItem_EditTrack:
			if (gpRaceData->m_numLeagueRaces > 0) {
				cLeagueTracks* list = (cLeagueTracks*) pMenuItems[17];
				if ((m_menuFlags & 1) != 0) {
					gpRaceData->m_currLeagueRace = list->m_selected;
					PushMenu(tMenuChooseWorld, tMenuControlSecondaries, 0);
				} else {
					list->SetControlsActive(1);
					SetControlsActive(0);
				}
				break;
			}
			// falls through (as in the original)
		case eLeagueItem_RandomTrack:
			if (gpRaceData->m_numLeagueRaces < 10) {
				int roll[2] = {0, 0};
				int devices[5] = {0, 0, 0, 0, 0};
				int i;
				for (i = 0; i < 2; i++) {
					int n = 0;
					if (i == 0) {
						int found = 0;
						int* out = devices;
						for (n = 0; n < 5; n++) {
							if (gpGameData->m_trackLockData.IsControllerActive(n) != 0) {
								*out = n;
								found++;
								out++;
							}
						}
						n = found;
					} else {
						n = (roll[0] != 0) + 4;
					}
					cRandomInt* rng = &cRandom::GetRandomWrapper()->m_int1;
					rng->m_seed = rng->m_seed * rng->m_mul + rng->m_add;
					roll[i] = ((int) ((((int) rng->m_seed >> 8) & 0xffffff) * n)) >> 24;
				}
				gpRaceData->m_leagueWorldIDs[gpRaceData->m_numLeagueRaces] = devices[roll[0]];
				gpRaceData->m_leagueTrackIDs[gpRaceData->m_numLeagueRaces] = roll[1] + 1;
				gpRaceData->m_leagueNumLaps[gpRaceData->m_numLeagueRaces] =
					DefaultNumberOfLapsPerTrack[gpRaceData->m_leagueWorldIDs[gpRaceData->m_numLeagueRaces] * 5 + gpRaceData->m_leagueTrackIDs[gpRaceData->m_numLeagueRaces] - 1];
				gpRaceData->m_numLeagueRaces = gpRaceData->m_numLeagueRaces + 1;
				int changed2;
				((cLeagueTracks*) pMenuItems[17])->Update(changed2, sFeInputClear());
			}
			if (gpRaceData->m_numLeagueRaces >= 10) {
				Selected(m_depth) = 0;
				HighlightItem(4, 0);
				HighlightItem(0, 1);
				m_greyedOutOptions[4] = 1;
				m_texts[4]->SetColour(*(const cBGRA*) &GreyedOutColour);
				m_greyedOutOptions[1] = 1;
				m_texts[1]->SetColour(*(const cBGRA*) &GreyedOutColour);
			} else {
				m_greyedOutOptions[0] = 0;
				m_texts[0]->SetColour(cBGRA(0xffffffffu));
				m_greyedOutOptions[2] = 0;
				m_texts[2]->SetColour(cBGRA(0xffffffffu));
				m_greyedOutOptions[3] = 0;
				m_texts[3]->SetColour(cBGRA(0xffffffffu));
			}
			break;
		case eLeagueItem_Back:
			if (gpRaceData->m_gameType == tGameTypeNetwork) {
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
	case tMenuChooseWorld:
		switch (item) {
		case eChooseWorldItem_World0:
		case eChooseWorldItem_World1:
		case eChooseWorldItem_World2:
		case eChooseWorldItem_World3:
		case eChooseWorldItem_World4: {
			int kind;
			switch (item) {
			case eChooseWorldItem_World1:
				kind = 2;
				break;
			case eChooseWorldItem_World2:
				kind = 3;
				break;
			case eChooseWorldItem_World3:
				kind = 1;
				break;
			case eChooseWorldItem_World4:
				kind = 4;
				break;
			default:
				kind = 0;
				break;
			}
			if (gpRaceData->m_raceType == tRaceTypeLeague) {
				gpRaceData->m_leagueWorldIDs[gpRaceData->m_currLeagueRace] = kind;
			} else {
				gpRaceData->m_worldID = kind;
			}
			gpGameData->m_lastSelectedWorld = kind;
			if (gpRaceData->m_raceType == tRaceTypeBattle) {
				if (demos->StateMenu(1) != 0) {
					m_nextActivePlayers = 1;
					PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
				} else {
					result = 0;
					PlayMenuSound(2);
				}
			} else if (gpRaceData->m_raceType == tRaceTypeBonusGame) {
				PushMenu(tMenuChooseBonusGame, tMenuControlSameAsParent, 0);
			} else if (GetParentMenuType() == 4) {
				FinishMenu(0);
				m_menuReturnVal = tMenuReturnCarBuilder;
			} else {
				PushMenu(tMenuChooseTrack, tMenuControlSameAsParent, 0);
			}
			break;
		}
		case eChooseWorldItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseTrack:
		switch (item) {
		case eChooseTrackItem_Track0:
		case eChooseTrackItem_Track1:
		case eChooseTrackItem_Track2:
		case eChooseTrackItem_Track3:
		case eChooseTrackItem_Track4: {
			int kind;
			if (gpRaceData->m_raceType == tRaceTypeInvalid) {
				break;
			}
			item = item + 1;
			if (gpRaceData->m_raceType == tRaceTypeLeague) {
				kind = gpRaceData->m_leagueWorldIDs[gpRaceData->m_currLeagueRace];
				gpRaceData->m_leagueTrackIDs[gpRaceData->m_currLeagueRace] = item;
			} else {
				kind = gpRaceData->m_worldID;
				gpRaceData->m_trackID = item;
			}
			gpGameData->m_lastSelectedTrack[kind] = item;
			if (gpRaceData->m_raceType == tRaceTypeTimeAttack) {
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				PushMenu(tMenuChooseNumberOfLaps, tMenuControlSameAsParent, 0);
			}
			break;
		}
		case eChooseTrackItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuChooseNumberOfLaps:
		if (item == eChooseNumberOfLapsItem_Confirm) {
			if (gpRaceData->m_raceType == tRaceTypeLeague) {
				SaveMenuData();
				gpRaceData->m_currLeagueRace = gpRaceData->m_currLeagueRace + 1;
				if (gpRaceData->m_currLeagueRace > gpRaceData->m_numLeagueRaces) {
					gpRaceData->m_numLeagueRaces = gpRaceData->m_currLeagueRace;
				}
				RestartMenu(tMenuControlSecondaries, tMenuLeague);
			} else if (demos->StateMenu(1) != 0) {
				m_nextActivePlayers = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuChooseBonusGame:
		switch (item) {
		case eChooseBonusGameItem_Game0:
		case eChooseBonusGameItem_Game1:
			gpRaceData->m_trackID = item + 1;
			if (demos->StateMenu(1) != 0) {
				m_nextActivePlayers = 1;
				PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eChooseBonusGameItem_Back:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuEnterName:
		result = 0;
		if (item == eEnterNameItem_Confirm) {
			wchar_t* name;
			if (GetNameEntryString(0, name) != 0) {
				gpGameData->SetPlayerName(
					sPlayerName(name),
					~(unsigned int) m_activePlayers & 1
				);
				if (gpRaceData->m_adventureMode != 0) {
					FinishMenu(0);
					m_menuReturnVal = tMenuReturnCharacterBuilder;
				} else {
					PushMenu(tMenuChooseRacer, tMenuControlSameAsParent, 0);
				}
			}
		}
		break;
	case tMenuChooseRacer:
		if (item == eChooseRacerItem_Confirm) {
			if (gpRaceData->m_raceType == tRaceTypeBonusGame && gpRaceData->m_worldID == tWorldSandyBay) {
				gpRaceData->m_racerData[~(unsigned int) m_activePlayers & 1].m_bricks =
					*(sBrickCreationWrapper*) gTheGameManager.m_pSecondaryManager->m_pCarCreationData[0x2d]; // 0x234
				PushMenu(tMenuConfirm, tMenuControlSameAsParent, 0);
			} else {
				PushMenu(tMenuChooseCar, tMenuControlSameAsParent, 0);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuChooseCar:
		if (item == eChooseCarItem_Confirm) {
			if (gpRaceData->m_raceType == tRaceTypeLeague) {
				if (gpRaceData->m_gameType == tGameTypeSplitScreen && m_activePlayers == 1) {
					if (demos->StateMenu(2) != 0) {
						m_nextActivePlayers = 2;
						PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				} else {
					m_nextActivePlayers = m_activePlayers | 1;
					PushMenu(tMenuLeague, tMenuControlSameAsParent, 0);
				}
			} else {
				PushMenu(tMenuConfirm, tMenuControlSameAsParent, 0);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuConfirm:
		if (item == eConfirmItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				int flag = 1;
				if (gpRaceData->m_gameType == tGameTypeSplitScreen && m_activePlayers == 1) {
					flag = 0;
					if (demos->StateMenu(2) != 0) {
						m_nextActivePlayers = 2;
						PushMenu(tMenuEnterName, tMenuControlSameAsParent, 0);
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				}
				if (gpRaceData->m_gameType == tGameTypeNetwork) {
					if (FE_NET->m_mode == 1) {
						if (FE_NET->StartServer() != 0) {
							PushMenu(tMenuLobby, tMenuControlSameAsParent, 0);
						}
					} else {
						PushMenu(tMenuChooseSession, tMenuControlSameAsParent, 0);
					}
				} else if (flag != 0) {
					if (demos->StateMenu(m_activePlayers | 1) != 0) {
						m_activePlayers = m_activePlayers | 1;
						FinishMenu(1);
						m_menuReturnVal = tMenuReturnRace;
					} else {
						result = 0;
						PlayMenuSound(2);
					}
				}
			} else if (gpRaceData->m_raceType != tRaceTypeLeague && (gpRaceData->m_gameType != tGameTypeNetwork || FE_NET->m_mode != 2)) {
				RestartMenu(tMenuControlSecondaries, tMenuChooseWorld);
			} else {
				RestartMenu(tMenuControlSecondaries, tMenuEnterName);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuRacePause:
		switch (item) {
		case eRacePauseItem_Resume:
			if (demos->StateMenu(m_activePlayers) != 0) {
				PopMenu(1, 1);
				m_menuReturnVal = tMenuReturnResume;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eRacePauseItem_Restart:
			PushMenu(tMenuPauseRestartYesNo, tMenuControlSameAsParent, 0);
			break;
		case eRacePauseItem_MusicAdjust:
			PushMenu(tMenuPauseMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case eRacePauseItem_SFXAdjust:
			PushMenu(tMenuPauseSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case eRacePauseItem_Save:
			if (gpRaceData->m_adventureMode != 0) {
				m_loadSaveState = tMenuLoadSaveSavingAdventure;
			} else {
				m_loadSaveState = tMenuLoadSaveSavingOptions;
			}
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eRacePauseItem_Quit:
			PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuFoyerPause:
		switch (item) {
		case eFoyerPauseItem_Resume:
			if (demos->StateMenu(m_activePlayers) != 0) {
				PopMenu(1, 1);
				m_menuReturnVal = tMenuReturnResume;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case eFoyerPauseItem_MusicAdjust:
			PushMenu(tMenuPauseMusicAdjust, tMenuControlSameAsParent, 0);
			break;
		case eFoyerPauseItem_SFXAdjust:
			PushMenu(tMenuPauseSFXAdjust, tMenuControlSameAsParent, 0);
			break;
		case eFoyerPauseItem_Save:
			if (gpRaceData->m_adventureMode != 0) {
				m_loadSaveState = tMenuLoadSaveSavingAdventure;
			} else {
				m_loadSaveState = tMenuLoadSaveSavingOptions;
			}
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eFoyerPauseItem_Quit:
			PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuPauseRestartYesNo:
		if (item == eYesNoItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				if (demos->StateMenu(m_activePlayers) != 0) {
					FinishMenu(1);
					m_menuReturnVal = tMenuReturnRestart;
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
	case tMenuCatchUp:
	case tMenuSFXAdjust:
	case tMenuMusicAdjust:
	case tMenuSoundQuality:
	case tMenuVibration:
	case tMenuPauseMusicAdjust:
	case tMenuPauseSFXAdjust:
		switch (item) {
		case eAdjustItem_Done:
			PopMenu(1, 1);
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuPauseQuitYesNo:
		if (item == eYesNoItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				FinishMenu(1);
				m_menuReturnVal = tMenuReturnQuit;
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuLoadSaveYesNo:
		if (item == eYesNoItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				if (m_loadSaveState != tMenuLoadSaveLoadingOptions && m_loadSaveState != tMenuLoadSaveLoadingAdventure) {
					gTheGameManager.m_pSecondaryManager->LoadGame();
				} else {
					gTheGameManager.m_pSecondaryManager->FUN_004293b0();
				}
			} else {
				PopMenu(1, 1);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuBootLoadGame:
		if (item == eYesNoItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				m_loadSaveState = tMenuLoadSaveLoadingOptions;
				gTheGameManager.m_pSecondaryManager->FUN_004293b0();
			} else {
				StartNewRootMenu(tMenuMainMenu);
			}
		} else {
			result = 0;
		}
		break;
	case tMenuPostRace:
		switch (item) {
		case ePostRaceItem_Restart:
			if (demos->StateMenu(m_activePlayers) != 0) {
				PopMenu(1, 1);
				m_menuReturnVal = tMenuReturnRestart;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case ePostRaceItem_NextRace:
			if (demos->StateMenu(m_activePlayers) != 0) {
				PopMenu(1, 1);
				m_menuReturnVal = tMenuReturnNextRace;
			} else {
				result = 0;
				PlayMenuSound(2);
			}
			break;
		case ePostRaceItem_Replay:
			PopMenu(1, 1);
			m_menuReturnVal = tMenuReturnReplay;
			break;
		case ePostRaceItem_Explore:
			PopMenu(1, 1);
			m_menuReturnVal = tMenuReturnExplore;
			break;
		case ePostRaceItem_Quit:
			if (gpRaceData->m_adventureMode != 0) {
				PushMenu(tMenuPauseQuitYesNo, tMenuControlSameAsParent, 0);
			} else {
				FinishMenu(1);
				m_menuReturnVal = tMenuReturnQuit;
			}
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuBootCheckSpace:
		result = 0;
		break;
	case tMenuSparkyFoyer:
		switch (item) {
		case eSparkyFoyerItem_Resume:
			PopMenu(1, 1);
			m_menuReturnVal = tMenuReturnResume;
			break;
		case eSparkyFoyerItem_Save:
			m_loadSaveState = tMenuLoadSaveSavingAdventure;
			PushMenu(tMenuLoadSaveYesNo, tMenuControlSameAsParent, 0);
			break;
		case eSparkyFoyerItem_Explore:
			PopMenu(1, 1);
			m_menuReturnVal = tMenuReturnExplore;
			break;
		default:
			result = 0;
			break;
		}
		break;
	case tMenuSparkySaveGame:
		if (item == eYesNoItem_Confirm) {
			if (GetYesNoValue(0) != 0) {
				m_loadSaveState = tMenuLoadSaveSavingAdventure;
				gTheGameManager.m_pSecondaryManager->LoadGame();
			} else {
				FinishMenu(1);
				m_menuReturnVal = tMenuReturnAdventure;
			}
		} else {
			result = 0;
		}
		break;
	case tMenuJumpPoint:
		if (item >= eJumpPointItem_Point0 && item <= eJumpPointItem_Point3) {
			int kind;
			switch (item) {
			case eJumpPointItem_Point1:
				kind = 0xb;
				break;
			case eJumpPointItem_Point2:
				kind = 9;
				break;
			case eJumpPointItem_Point3:
				kind = 0xc;
				break;
			default:
				kind = 10;
				break;
			}
			gTheGameManager.m_pStoryManager->SetTargetJumpPoint(kind);
			FinishMenu(1);
			m_menuReturnVal = tMenuReturnAdventure;
		} else {
			result = 0;
		}
		break;
	case tMenuBonusAward:
		if (item >= eBonusAwardItem_Bonus0 && item <= eBonusAwardItem_Bonus2) {
			gTheGameManager.m_pStoryManager->AwardCarBonus(item);
			if (gpRaceData->m_pRacer[0] != 0) {
				gpRaceData->m_pRacer[0]->PlaySound(cLegoRacer::tSoundCarBonus);
			}
			result = 0;
			FinishMenu(1);
			m_menuReturnVal = tMenuReturnBonusAwarded;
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
	case tMenuLoadSaveYesNo:
		switch (m_loadSaveState) {
		case tMenuLoadSaveLoadingOptions:
		case tMenuLoadSaveSavingOptions:
		case tMenuLoadSaveSavingAdventure:
			if (GetGrannyMenuType() == tMenuSparkySaveGame && p_flag) {
				FinishMenu(1);
				m_menuReturnVal = tMenuReturnAdventure;
			} else if (GetRootMenuType() == tMenuBootLoadGame && p_flag) {
				StartNewRootMenu(tMenuMainMenu);
			} else {
				PopMenu(1, 1);
			}
			break;
		case tMenuLoadSaveLoadingAdventure:
			if (p_flag != 0) {
				FinishMenu(1);
				m_menuReturnVal = tMenuReturnAdventure;
			} else {
				RestartMenu(tMenuControlSecondaries, tMenuAdventure);
			}
		}
		break;
	case tMenuBootLoadGame:
		StartNewRootMenu(tMenuMainMenu);
		break;
	case tMenuSparkySaveGame:
		FinishMenu(1);
		m_menuReturnVal = tMenuReturnAdventure;
		break;
	}
	m_loadSaveState = tMenuLoadSaveInactive;
}

// FUNCTION: LEGORACERS2 0x422710
void cMenuManager::SaveMenuData()
{
	switch (Level(m_depth).m_screen) {
	case tMenuLanguage: {
		const int* table = cApplication::GetApp()->IsNTSCBuild() != 0 ? LanguageTableNTSC : LanguageTablePAL;
		int value = table[GetStringValue(0) * 2];
		if (value != gpGameData->m_language) {
			gpGameData->m_language = (eLanguageType) value;
			gTheGameManager.m_pSecondaryManager->SetNewLanguage(value);
		}
		break;
	}
	case tMenuCatchUp:
		gpGameData->m_catchUp = GetOnOffValue(0);
		break;
	case tMenuGraphics: {
		int a = FloatToInt(GetSliderValue(0) * 9.0f) + 1;
		int b = FloatToInt(GetSliderValue(1) * 9.0f) + 1;
		int c = FloatToInt(GetSliderValue(2) * 4.0f) + 1;
		int changed = 0;
		if (a != gpGameData->m_detailLevel || b != gpGameData->m_imageQuality || c != gpGameData->m_graphicsCompression) {
			gpGameData->m_detailLevel = a;
			changed = 1;
			gpGameData->m_imageQuality = b;
			gpGameData->m_graphicsCompression = c;
			gpRenderer->SetOptions(gpGameData->m_detailLevel, gpGameData->m_imageQuality, gpGameData->m_graphicsCompression);
		}
		int count = gTheGameManager.m_pSecondaryManager->m_numAvailableScreenReses;
		if (count > 1) {
			int index = FloatToInt(GetSliderValue(3) * (count - 1));
			sDisplayMode* entry = &gTheGameManager.m_pSecondaryManager->m_unk0x264[index];
			sDisplayMode cur;
			cur.m_width = gpDisplayChars->m_width;
			cur.m_height = gpDisplayChars->m_height;
			cur.m_bpp = gpDisplayChars->m_bpp;
			if (entry->m_width != cur.m_width || entry->m_height != cur.m_height || entry->m_bpp != cur.m_bpp) {
				if (gTheGameManager.m_pSecondaryManager->FUN_00429620(entry) != 0) {
					changed = 1;
				}
			}
		}
		if (changed) {
			gpGameData->m_vRAMSchemeGame = tVRAMHighQuality;
			gpGameData->m_vRAMSchemeSecondaries = tVRAMHighQuality;
		}
		break;
	}
	case tMenuSFXAdjust:
		gpGameData->m_sFXVolume = GetDialValue(0);
		break;
	case tMenuMusicAdjust: {
		gpGameData->m_musicVolume = GetDialValue(0);
		break;
	}
	case tMenuSoundQuality: {
		int value = GetStringValue(0);
		if (value != gpGameData->m_soundQuality) {
			gpGameData->m_soundQuality = value;
			gTheGameManager.m_pSecondaryManager->SetSoundQuality();
			gTheGameManager.PlayMusic(tMusicMenu, 1);
		}
		break;
	}
	case tMenuVibration: {
		unsigned int player = ~(unsigned int) m_activePlayers & 1;
		gpGameData->m_rumbleOn[player] = GetOnOffValue(0);
		break;
	}
	case tMenuChooseNumberOfLaps: {
		int value = GetNumberValue(0);
		if (gpRaceData->m_raceType == tRaceTypeLeague) {
			gpRaceData->m_leagueNumLaps[gpRaceData->m_currLeagueRace] = value;
		} else {
			gpGameData->m_numberOfLapsPerTrack[gpRaceData->m_worldID * 5 + gpRaceData->m_trackID - 1] = value;
		}
		break;
	}
	case tMenuChooseRacer: {
		unsigned int player = ~(unsigned int) m_activePlayers & 1;
		sInitRacerData* rec = &gpRaceData->m_racerData[player];
		gpGameData->m_lastSelectedCharacter[player] = GetMiniFigInfo(0, *(sCharacterInfo*) &rec->m_character);
		if (rec->m_character.m_faceID < 5) {
			rec->m_male = 1;
		} else {
			rec->m_male = 0;
		}
		break;
	}
	case tMenuChooseCar: {
		unsigned int player = ~(unsigned int) m_activePlayers & 1;
		sInitRacerData* rec = &gpRaceData->m_racerData[player];
		int value = GetCCData(0, rec->m_bricks);
		if (gpRaceData->m_raceType != tRaceTypeBonusGame || gpRaceData->m_worldID != tWorldSandyBay) {
			gpGameData->m_lastSelectedCar[player] = value;
		}
		break;
	}
	case tMenuPauseMusicAdjust:
		gpGameData->m_musicVolume = GetDialValue(0);
		break;
	case tMenuPauseSFXAdjust:
		gpGameData->m_sFXVolume = GetDialValue(0);
		break;
	}
}

// FUNCTION: LEGORACERS2 0x422b30
int cMenuManager::UpdateLeftRightMenuItems(const sEdgeControlData& p_rect, int& p_hit, int& p_item)
{
	int changed;
	int result = 0;
	cMenuItem** page = pMenuItems;
	int count = 18;
	int selected = Selected(m_depth);
	sEdgeControlData rect;
	FUN_inline_ClearInput(&rect);
	p_hit = 0;
	p_item = -1;
	do {
		cMenuItem* item = *page;
		if (item && item->m_active) {
			if (item->m_id == selected) {
				rect = p_rect;
			} else {
				rect.EdgeAxesBits = 0;
				rect.AxesBits = 0;
				rect.m_pressed = 0;
				rect.m_buttons = 0;
			}
			changed = -1;
			switch (item->Update(changed, rect)) {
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
			p_hit = 1;
			if (changed != -1) {
				p_item = changed;
			}
		}
		page++;
		count--;
	} while (count != 0);
	return result;
}

// FUNCTION: LEGORACERS2 0x422c60
void cMenuManager::UpdateDynamicMenuOptions(const sEdgeControlData& p_input)
{
	if (m_depth != 0 && m_fadeMode == tMenuFadeModeNormal) {
		switch (m_screen) {
		case tMenuLeague: {
			cMenuItem* item = pMenuItems[17];
			int selected;
			if (item->Update(*((int*) &selected), *((sEdgeControlData*) &p_input)) == 2) {
				SelectMenuItem();
			}
			if (selected != -1) {
				PlayMenuSound(selected);
			}
			if ((m_menuFlags & 1) && ((int*) item)[0x12] == 0) {
				SetControlsActive(1);
				return;
			}
			break;
		}
		case tMenuLobby: {
			int selected;
			const sEdgeControlData* input = &p_input;
			cMenuItem** page = &pMenuItems[14];
			for (int i = 3; i != 0; i--, page++) {
				if ((*page)->m_active) {
					(*page)->Update(*((int*) &selected), *((sEdgeControlData*) input));
				}
			}
			if ((m_menuFlags & 1) &&
				((FE_NET->m_serverState != 2 && FE_NET->m_clientState != 4) || FE_NET->m_unk0x2a84 == 0)) {
				SetControlsActive(1);
				return;
			}
			break;
		}
		case tMenuChooseSession:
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
	cNetworkControl* state = FE_NET;
	const char* record = state->m_sessions;
	for (int i = 0; i < 5; i++, record += 0x8c) {
		const char* name = record;
		if (i >= state->m_maxSessions || record == 0) {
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
			m_greyedOutOptions[i] = 0;
			color = sFeColour(0xff, 0xff, 0xff, 0xff).m_value;
		} else {
			m_greyedOutOptions[i] = 1;
			color = GreyedOutColour.m_value;
		}
		if (!keep || sel != i) {
			m_texts[i]->SetText(wide.m_chars, 1, 0);
			m_texts[i]->SetColour(*(const cBGRA*) &color);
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
		m_menuFlags = m_menuFlags & ~1;
	} else {
		m_menuFlags = m_menuFlags | 1;
	}
	HighlightItem(m_depth == 0 ? -1 : Selected(m_depth), 1);
}

// FUNCTION: LEGORACERS2 0x422fa0
void cMenuManager::SetWaitForKeyPress(int p_flag)
{
	if (p_flag) {
		m_menuFlags = m_menuFlags | 2;
	} else {
		m_menuFlags = m_menuFlags & ~2;
	}
	SetControlsActive(p_flag == 0);
}

// FUNCTION: LEGORACERS2 0x422fd0
void cMenuManager::SetActivePlayers(int p_style)
{
	Level(m_depth).m_style = p_style;
	m_activePlayers = p_style;
}

// FUNCTION: LEGORACERS2 0x422ff0
void cMenuManager::SetNextActivePlayers(int p_style)
{
	m_nextActivePlayers = p_style;
}

// FUNCTION: LEGORACERS2 0x423000
void cMenuManager::PlayMenuSound(int p_index)
{
	gTheGameManager.m_pSecondaryManager->m_pSounds[p_index]->StartSound();
}

// FUNCTION: LEGORACERS2 0x423020
int cMenuManager::IsOptionValid(int p_index)
{
	if (p_index < 0 || p_index > 5 || m_texts[p_index]->m_text[0] == 0 || (p_index <= 4 && m_greyedOutOptions[p_index] != 0)) {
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
	if (m_fadeMode == tMenuFadeModeFadeOut) {
		return 0;
	}
	p_pos[0] = m_menuBoundMin.m_x;
	p_pos[1] = m_menuBoundMin.m_y;
	p_size[0] = m_menuBoundMax.m_x;
	p_size[1] = m_menuBoundMax.m_y;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4230d0
void cMenuManager::GetMenuBounds(sVec2& p_pos, sVec2& p_size)
{
	((float*) &p_pos)[0] = m_menuTabBoundMin.m_x;
	((float*) &p_pos)[1] = m_menuTabBoundMin.m_y;
	((float*) &p_size)[0] = m_menuTabBoundMax.m_x;
	((float*) &p_size)[1] = m_menuTabBoundMax.m_y;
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
				p_text->SetText(i + base, 0, 0);
				float width = p_text->StringWidth;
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
	*(sVec2*) &m_menuBoundMin.m_x = sVec2(1.0f, 1.0f);
	*(sVec2*) &m_menuBoundMax.m_x = sVec2(0.0f, 0.0f);
	sVec2& mn = *(sVec2*) &m_menuBoundMin.m_x; // UNSURE-REF: reference local reproduces original order; author intent unverified
	sVec2& mx = *(sVec2*) &m_menuBoundMax.m_x; // UNSURE-REF: reference local reproduces original order; author intent unverified
	cTextString** text = m_texts;
	int i;
	for (i = 8; i != 0; i--, text++) {
		if ((*text)->m_text[0] != 0) {
			sVec2 topLeft;
			sVec2 bottomRight;
			(*text)->GetStringBounds(topLeft, bottomRight);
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
		if (item != 0 && item->m_active != 0 && item->m_separateFromMenu == 0) {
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
	case tMenuChooseSession: {
		sVec2 lo;
		sVec2 hi;
		lo.m_x = m_menuPos.m_x - 0.25f;
		hi.m_x = m_menuPos.m_x + 0.25f;
		if (lo.m_x >= 0.0f) {
			m_menuBoundMin.m_x = lo.m_x;
		}
		if (hi.m_x >= 0.0f) {
			m_menuBoundMax.m_x = hi.m_x;
		}
		break;
	}
	case tMenuLobby:
		if (FE_NET->m_mode == 1) {
			sVec2 topLeft;
			sVec2 bottomRight;
			m_texts[1]->SetText(0x10b, 1, 0);
			m_texts[1]->GetStringBounds(topLeft, bottomRight);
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
			m_texts[1]->SetText(0xf3, 1, 0);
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
			float width = text->StringWidth;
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
		if ((~m_activePlayers & 1) == 0) {
			p_index = NiceRedColour.m_value;
		} else {
			p_index = NiceBlueColour.m_value;
		}
		text->SetColour(*(const cBGRA*) &p_index);
		if (m_numTexts > 1 && (m_menuFlags & 1) == 0) {
			text->m_desc.m_flags |= 0x40;
			return;
		}
	} else {
		p_index = -1;
		text->SetColour(*(const cBGRA*) &p_index);
	}
	text->m_desc.m_flags &= ~0x40;
}

// FUNCTION: LEGORACERS2 0x423640
void cMenuManager::StartYesNoSubMenu(const sVec2& p_a, int p_b, int p_c, int p_d, int p_e, int p_f)
{
	if (m_yesNoSubMenuActive == 0) {
		m_pYesNoSubItem->Begin(-1, p_a, p_b, p_c, p_d, p_e, p_f, 0.8f, 1, 1);
		m_yesNoSubMenuActive = 1;
		m_deBounce = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4236a0
void cMenuManager::SetMenuClipWindow(const sVec2& p_min, const sVec2& p_max)
{
	int i;
	for (i = 0; i < 8; i++) {
		m_texts[i]->SetClipWindow(p_min, p_max);
	}
	for (i = 0; i < 18; i++) {
		cMenuItem* page = pMenuItems[i];
		if (page && page->m_active && page->m_separateFromMenu == 0 && page->m_needsMenuBox == 0 && page->m_needsTab == 0) {
			page->SetClipWindow(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x423710
void cMenuManager::SetTabClipWindow(const sVec2& p_min, const sVec2& p_max)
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
int cMenuManager::GetMiniFigInfo(int p_id, sCharacterInfo& p_value)
{
	int result = -1;
	for (int i = 10; i < 11; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			result = ((cMiniFigSelect*) item)->GetMiniFigInfo(p_value);
			break;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4238e0
int cMenuManager::GetCCData(int p_id, sBrickCreationWrapper& p_out)
{
	for (int i = 11; i < 12; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			sBrickCreationWrapper* blob = 0;
			int result = ((cCarSelect*) item)->GetCCData(*((sCarBrickData**) &blob));
			if (blob == 0) {
				return result;
			}
			p_out = *blob;
			return result;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423940
int cMenuManager::GetNameEntryString(int p_id, wchar_t*& p_out)
{
	for (int i = 12; i < 13; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			wchar_t* value = (wchar_t*) ((sPageFlag*) item)->GetName();
			p_out = value;
			return value != 0;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x423980
int cMenuManager::GetControllerConfigMapping(int p_id, sLegoControllerMappings& p_value)
{
	for (int i = 13; i < 14; i++) {
		cMenuItem* item = pMenuItems[i];
		if (item->m_id == p_id) {
			cControllerConfig* mode = (cControllerConfig*) item;
			if (mode->m_selected == 0xe) {
				mode->FUN_00416a80(&p_value);

				return 1;
			}
			return 0;
		}
	}
	return 1;
}
