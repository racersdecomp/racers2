#include "speedconv.h"
#include "gamestatics.h"
#include "unk463b60.h"

#include "factoryrefs.h"
#include "maths.h"
#include "profile.h"
#include "scrollingmenu.h"
#include "unk554470.h"
#include "display.h"
#include "soundmanager.h"

// The front-end character builder (unit 0x463b60 - 0x4654b0). The stubs from 0x463b60 to 0x463ca0 are the
// maths.h initialiser and the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x532730
static const float k_unk0x532730 = 0.9f;

// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x570d80
static float g_scrollLimitX = k_unk0x532730 - 0.05f;

// PS2 Character Builder.cpp fig_init; its D10 bucket (0x27e) sorts it after CharacterBuilderAmbLightCol (0x234) as in the original.
// GLOBAL: LEGORACERS2 0x570d00
static sInitLegoMiniFig fig_init(0, 5, 0, 0, 0, NoName);

// GLOBAL: LEGORACERS2 0x570cf8
static cRGBA CharacterBuilderAmbLightCol(0x96, 0x96, 0x96, 0xff);

// The two lights of the builder scene. Colours and direction are by-value temporaries handed to the inline
// constructor, which gives the table its dynamic initialiser (0x463ca0).

// The array's name fixes its .bss order (last in this unit): do not rename it.
// GLOBAL: LEGORACERS2 0x570d88
static sLightInit s_characterLights[2] = {
	sLightInit(sColour(0.5f, 0.5f, 0.5f, 1.0f), sColour(1.0f, 1.0f, 1.0f, 1.0f),
		sColour(1.0f, 1.0f, 1.0f, 1.0f), Vector(1.0f, -1.0f, 0.0f)),
	sLightInit(sColour(0.7f, 0.7f, 0.7f, 1.0f), sColour(1.0f, 1.0f, 1.0f, 1.0f),
		sColour(1.0f, 1.0f, 1.0f, 1.0f), Vector(-1.0f, 1.0f, -1.0f))
};

// The rows and items of the character builder menu (cCharacterBuilderManager::BuildScrollingMenu).
// GLOBAL: LEGORACERS2 0x544b98
sInitScrollingMenuTier CharacterBuilderMenuTiers[5] = {
	{ 0, -1, 83, 1 },
	{ 1, 0, 84, 1 },
	{ 2, 1, 85, 1 },
	{ 3, 2, 86, 1 },
	{ 4, 3, 87, 0 },
};

// GLOBAL: LEGORACERS2 0x544be8
int NumCharacterBuilderMenuTiers = 5;

// GLOBAL: LEGORACERS2 0x544bf0
cScrollingMenu::sInitScrollingMenuItem CharacterBuilderMenuItems[34] = {
	{ 0, 1, 0, "Game Data\\Frontend\\Body Parts\\head_goofy.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 1, "Game Data\\Frontend\\Body Parts\\head_sanister.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 2, "Game Data\\Frontend\\Body Parts\\head_rock_raider.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 3, "Game Data\\Frontend\\Body Parts\\head_man.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 4, "Game Data\\Frontend\\Body Parts\\head_jack.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 5, "Game Data\\Frontend\\Body Parts\\head_girl2.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 6, "Game Data\\Frontend\\Body Parts\\head_girl1.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 7, "Game Data\\Frontend\\Body Parts\\head_ice_queen.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 0, "Game Data\\Frontend\\Body Parts\\hat_workman.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 1, "Game Data\\Frontend\\Body Parts\\hat_bush.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 2, "Game Data\\Frontend\\Body Parts\\hat_cap.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 3, "Game Data\\Frontend\\Body Parts\\hat_fireman.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 4, "Game Data\\Frontend\\Body Parts\\hat_helmet1.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 5, "Game Data\\Frontend\\Body Parts\\hat_helmet2.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 6, "Game Data\\Frontend\\Body Parts\\hat_stunt.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 1, 2, 7, "Game Data\\Frontend\\Body Parts\\hat_arctic.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 0, "Game Data\\Frontend\\Body Parts\\torso_captain_ross.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 1, "Game Data\\Frontend\\Body Parts\\torso_girl.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 2, "Game Data\\Frontend\\Body Parts\\torso_goofy.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 3, "Game Data\\Frontend\\Body Parts\\torso_pilot.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 4, "Game Data\\Frontend\\Body Parts\\torso_rock_raider.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 5, "Game Data\\Frontend\\Body Parts\\torso_sheriff.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 6, "Game Data\\Frontend\\Body Parts\\torso_space_ranger.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 7, "Game Data\\Frontend\\Body Parts\\torso_workman.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 0, "Game Data\\Frontend\\Body Parts\\legs_yellow_black.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 1, "Game Data\\Frontend\\Body Parts\\legs_red.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 2, "Game Data\\Frontend\\Body Parts\\legs_orange.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 3, "Game Data\\Frontend\\Body Parts\\legs_green.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 4, "Game Data\\Frontend\\Body Parts\\legs_grey_grey.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 5, "Game Data\\Frontend\\Body Parts\\legs_brown.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 6, "Game Data\\Frontend\\Body Parts\\legs_blue_black.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 3, 4, 7, "Game Data\\Frontend\\Body Parts\\legs_black_grey.tga", 0, 0, 0, -1, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 4, -1, 0, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, 0, 87, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 4, 0, 1, "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga", 0, 0, 0, 88, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
};

// GLOBAL: LEGORACERS2 0x5454f8
int NumCharacterBuilderMenuItems = 34;

// FUNCTION: LEGORACERS2 0x463ec0
cCharacterBuilderManager::cCharacterBuilderManager()
	: m_step(eBuilderInactive), m_menu(0x28), m_miniFigSlot(-1), m_cameraSlot(-1), m_ambientLightSlot(-1)
{
		for (int i = 0; i < 2; i++) {
		m_directionalLightSlots[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x463f20
cCharacterBuilderManager::~cCharacterBuilderManager()
{
}

// The icon table of the builder screen (25 sprites: pegs, logo parts, arrows...).
// GLOBAL: LEGORACERS2 0x543f50
sInitOverlayProps CharBuilderProps[25] = {
	{"b0", 0.0f, 0.25f, 1.0f, 1.0f, 0.1f, 0.125f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 4},
	{"b1", 0.0f, 0.0f, 1.0f, 0.13f, 0.1f, 0.13f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 4},
	{"racers_logo1", 0.0f, 0.0f, 0.1f, 0.13f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\LR2 Logo\\Ch Builder logo 01.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6},
	{"racers_logo2", 0.1f, 0.0f, 0.2f, 0.13f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\LR2 Logo\\Ch Builder logo 02.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6},
	{"racers_logo3", 0.2f, 0.0f, 0.3f, 0.13f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\LR2 Logo\\Ch Builder logo 03.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6},
	{"racers_logo4", 0.3f, 0.0f, 0.4f, 0.13f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\LR2 Logo\\Ch Builder logo 04.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6},
	{"racers_logo5", 0.4f, 0.0f, 0.5f, 0.13f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\LR2 Logo\\Ch Builder logo 05.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6},
	{"fig0", 0.05f, 0.33f, 0.0675f, 0.3625f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig1", 0.0675f, 0.33f, 0.3825f, 0.3625f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top mid.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig2", 0.3825f, 0.33f, 0.4f, 0.3625f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig3", 0.05f, 0.3625f, 0.0675f, 0.9475f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig4", 0.0675f, 0.3625f, 0.3825f, 0.9475f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig5", 0.3825f, 0.3625f, 0.4f, 0.9475f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig6", 0.05f, 0.9475f, 0.0675f, 0.98f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig7", 0.0675f, 0.9475f, 0.3825f, 0.98f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom mid.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"fig8", 0.3825f, 0.9475f, 0.4f, 0.98f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part0", 0.58f, 0.33f, 0.59749997f, 0.36080003f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part1", 0.59749997f, 0.33f, 0.8125f, 0.36080003f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top mid.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part2", 0.8125f, 0.33f, 0.83f, 0.36080003f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch top right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part3", 0.58f, 0.36080003f, 0.59749997f, 0.7392f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part4", 0.59749997f, 0.36080003f, 0.8125f, 0.7392f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part5", 0.8125f, 0.36080003f, 0.83f, 0.7392f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part6", 0.58f, 0.7392f, 0.59749997f, 0.77f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom left.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part7", 0.59749997f, 0.7392f, 0.8125f, 0.77f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom mid.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
	{"part8", 0.8125f, 0.7392f, 0.83f, 0.77f, 0.0f, 0.0f, 255, 255, 255, 255, "Game Data\\Frontend\\Ch Builder Bits\\ch bottom right.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 5},
};

// GLOBAL: LEGORACERS2 0x5445f4
int NumCharBuilderProps = 25;

// Height of one quarter-screen-wide square tile. The macro's extra paren layer matters: use it at every site.
#define CB_TILE_HEIGHT (cScrollingMenu::ASPECT_RATIO * 0.25f)

// Sets the screen up: the fixed sprites, the scrolling menu, five texts, the two part preview overlays and the
// red peg texture.
// FUNCTION: LEGORACERS2 0x463f40
void cCharacterBuilderManager::Initialise(cFont* p_font)
{
	m_font = p_font;
	m_overlays.Build(CharBuilderProps, NumCharBuilderProps);
	BuildScrollingMenu();
	m_unk0x2770 = m_font;
	sTextStringProps textDesc;
	textDesc.m_font = m_font;
	textDesc.m_scale = 0.71428573f;
	m_firstPromptText = g_overlayManager.GetTextString(textDesc, -1);
	m_firstPromptText->SetLayer(6);
	m_firstPromptShadow = g_overlayManager.GetTextString(textDesc, -1);
	m_firstPromptShadow->SetLayer(5);
	m_firstPromptShadow->SetColour(cBGRA(0, 0, 0, 0x80));
	m_secondPromptText = g_overlayManager.GetTextString(textDesc, -1);
	m_secondPromptText->SetLayer(6);
	m_secondPromptShadow = g_overlayManager.GetTextString(textDesc, -1);
	m_secondPromptShadow->SetLayer(5);
	m_secondPromptShadow->SetColour(cBGRA(0, 0, 0, 0x80));
	textDesc.m_scale = 0.6857143f;
	m_playerNameText = g_overlayManager.GetTextString(textDesc, -1);
	m_playerNameText->SetPosition(sPoint(0.225f, 0.9f), -1);
	m_playerNameText->SetLayer(6);
	m_playerNameText->SetScale(0.6857143f);
	sOverlayProps spriteDesc;
	spriteDesc.m_color = cBGRA(0xff, 0xff, 0xff, 0xff);
	spriteDesc.m_rect[0] = sPoint(0.0f, 0.0f);
	// Set again although the constructor zeroes them (the compiler drops the constructor's stores).
	spriteDesc.m_mode = 0;
	spriteDesc.m_transparency = tNotTransparent;
	spriteDesc.m_texture.m_page = -1;
	spriteDesc.m_rect[1] = sPoint(0.25f, CB_TILE_HEIGHT);
	// GetOverlay is called directly and gpRenderer read directly, as on PS2; wrappers change what gets inlined.
	m_partOverlay = g_overlayManager.GetOverlay(spriteDesc);
	m_previousPartOverlay = g_overlayManager.GetOverlay(spriteDesc);
	m_partOverlay->SetLayer(6);
	m_previousPartOverlay->SetLayer(6);
	m_pegTexture = gpRenderer->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", tMapTypeBase, -1, 1, 1);
	End();
}

// The per frame update of the builder screen. p_input is the input set (devices 0 - 2 are merged into one
// record). Returns 1 when the screen is done, -1 when the player went back a page, else 0.
// FUNCTION: LEGORACERS2 0x464240
int cCharacterBuilderManager::Update(float p_time, cSecondaryControls* p_input)
{
	int result = 0;
	int idx = -1;
	sEdgeControlData input;
	input.EdgeAxesBits = 0;
	input.AxesBits = 0;
	input.m_pressed = 0;
	input.m_buttons = 0;
	if (p_input) {
		for (int i = 0; i <= 2; i++) {
			if (p_input->IsControllerActive(i)) {
				input.MergeControlData(*p_input->GetEdgeControlData(i));
			}
		}
	}

	cMouseControl* cursor = gTheGameManager.m_pSecondaryManager->m_pMouseControl;
	if (cursor) {
		cursor->SetCursorActive(0);
	}

	DrawPartOverlays(p_time);
	if (m_step != eBuilderFinished) {
		cScrollingMenu* menu = &m_menu;
		if (menu->Update(p_time)) {
			sScrollingMenuItem selection;
			menu->GetCurrentSelection(selection);
			if (m_applyPending) {
				m_applyPending = 0;
				ApplyBodyPart(selection);
			}

			int select = input.m_pressed & 1;
			int nav = 0;
			if (select == 0) {
				if (input.AxesBits & 1) {
					nav = eSlideLeft;
				}
				else if (input.AxesBits & 2) {
					nav = eSlideRight;
				}
				else if (cursor && cursor->m_enabled) {
					switch (menu->CheckMouseActivation(cursor)) {
					case eMouseLeftArrow:
						nav = eSlideLeft;
						break;
					case eMouseRightArrow:
						nav = eSlideRight;
						break;
					case eMouseIcon:
						select = 1;
						break;
					}
				}
			}

			if (nav == eSlideLeft) {
				if (menu->MoveLeft()) {
					InitScrollingState(eSlideLeft, cScrollingMenu::LEFT_RIGHT_TIME);
					idx = 3;
				}
			}
			else if (nav == eSlideRight) {
				if (menu->MoveRight()) {
					InitScrollingState(eSlideRight, cScrollingMenu::LEFT_RIGHT_TIME);
					idx = 3;
				}
			}
			else if (select) {
				idx = SelectBodyPart(selection);
			}
			else if (input.m_pressed & 0x202) {
				idx = 2;
				if (selection.m_row != 0) {
					menu->MoveUp();
					InitScrollingState(eSlideUp, cScrollingMenu::UP_DOWN_TIME);
					m_step--;
					gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, (eNPCTextType) idx, -1.0f, m_player);
				}
				else {
					result = -1;
				}
			}
		}
	}
	else {
		m_finishedTime = p_time + m_finishedTime;
		if (m_finishedTime > 5.0f || (input.m_pressed & 1)) {
			result = 1;
			sInitRacerData* player = &gpRaceData->m_racerData[m_player];
			player->m_character = m_character;
			player->m_male = m_male;
			int who = m_player;
			gpGameData->m_storedCharacters[who] = m_character;
			gpGameData->m_lastSelectedCharacter[m_player] = who + 8;
		}
	}

	if (idx != -1) {
		cSoundVoice* sound = gTheGameManager.m_pSecondaryManager->m_pSounds[idx];
		if (sound) {
			sound->StartSound();
		}
	}

	return result;
}

// GLOBAL: LEGORACERS2 0x532728
static const float k_unk0x532728 = 0.009f;

// GLOBAL: LEGORACERS2 0x53272c
static const float k_unk0x53272c = 0.055f;

// GLOBAL: LEGORACERS2 0x532734
static const float k_unk0x532734 = 0.5f;

// GLOBAL: LEGORACERS2 0x532738
static const float k_unk0x532738 = 0.005f;

// Starts the screen for player p_player: shows the sprites, builds the minifig, takes the menu's current
// selection and lays the texts out around the 3D view.
// FUNCTION: LEGORACERS2 0x4644d0
void cCharacterBuilderManager::Begin(int p_player)
{
	m_step = eBuilderHead;
	m_player = p_player;
	gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, tNPCTextCharacterBuilder, -1.0f, p_player);
	m_overlays.Show();
	SetUpCamera();
	SetUpLights();
	SetUpMiniFig();
	m_menu.Show(m_pegTexture, 0);
	m_partOverlay->SetVisibility(1);
	m_slideTimeLeft = 0;
	sScrollingMenuItem selection;
	m_menu.GetCurrentSelection(selection);
	m_partPage = selection.m_texture;
	m_previousPartPage = -1;
	m_partOverlay->SetTexturePage(selection.m_texture);
	DrawPartOverlays(0);
	m_firstPromptText->SetText(0x396, 10, 0);
	m_firstPromptShadow->SetText(0x396, 10, 0);
	m_secondPromptText->SetText(0x397, 10, 0);
	m_secondPromptShadow->SetText(0x397, 10, 0);
	float firstWidth = m_firstPromptText->StringWidth;
	float secondWidth = m_secondPromptText->StringWidth;
	float x = firstWidth * 0.5f + (k_unk0x532730 - secondWidth);
	if (x > g_scrollLimitX) {
		x = g_scrollLimitX;
	}
	float minX = firstWidth + k_unk0x532734;
	if (x < minX) {
		x = minX;
	}
	sPoint pos;
	pos.m_x = x;
	float y = k_unk0x532728;
	pos.m_y = y;
	m_firstPromptText->SetPosition(pos, -1);
	pos.m_x = k_unk0x532738 + x;
	pos.m_y = k_unk0x532738 + k_unk0x532728;
	m_firstPromptShadow->SetPosition(pos, -1);
	float posX = k_unk0x532730;
	pos.m_x = posX;
	float posY = k_unk0x53272c;
	pos.m_y = posY;
	m_secondPromptText->SetPosition(pos, -1);
	pos.m_x = k_unk0x532738 + k_unk0x532730;
	pos.m_y = k_unk0x53272c + k_unk0x532738;
	m_secondPromptShadow->SetPosition(pos, -1);
	m_playerNameText->SetText(gpGameData->m_playerName[m_player].m_chars, 9, 0);
	m_applyPending = 1;
}

// GLOBAL: LEGORACERS2 0x532750
static const float k_unk0x532750 = 0.58f;


// GLOBAL: LEGORACERS2 0x53274c
static const float k_unk0x53274c = 0.762f;

// GLOBAL: LEGORACERS2 0x532758
static const float k_unk0x532758 = 0.55f;

// GLOBAL: LEGORACERS2 0x53275c
static const float k_unk0x53275c = 0.575f;

// GLOBAL: LEGORACERS2 0x532760
static const float k_unk0x532760 = 0.585f;


// FUNCTION: LEGORACERS2 0x464700
void cCharacterBuilderManager::End()
{
	m_step = eBuilderInactive;
	cNPCTextManager* mgr = gTheGameManager.m_pNPCTextManager;
	if (!mgr->m_id) {
		mgr->RemoveNPCText(tNPCTypeSparky);
	}
	m_overlays.Hide();
	m_menu.Hide();
	ReturnMiniFig();
	ReturnLights();
	ReturnCamera();
	m_partOverlay->SetVisibility(0);
	m_previousPartOverlay->SetVisibility(0);
	m_firstPromptText->SetText(-1, 0, 0);
	m_firstPromptShadow->SetText(-1, 0, 0);
	m_secondPromptText->SetText(-1, 0, 0);
	m_secondPromptShadow->SetText(-1, 0, 0);
	m_playerNameText->SetText(-1, 0, 0);
	m_step = eBuilderInactive;
}

// FUNCTION: LEGORACERS2 0x4647c0
void cCharacterBuilderManager::Destroy()
{
	m_playerNameText->Free();
	m_secondPromptShadow->Free();
	m_secondPromptText->Free();
	m_firstPromptShadow->Free();
	m_firstPromptText->Free();
	m_overlays.Destroy();
	m_menu.Destroy();
	m_partOverlay->Free();
	m_previousPartOverlay->Free();
	gpRenderer->UnloadTexture(m_pegTexture, 1);
}

// FUNCTION: LEGORACERS2 0x464840
void cCharacterBuilderManager::BuildScrollingMenu()
{
	m_menu.BeginBuild();
	int i = 0;
	if (0 < NumCharacterBuilderMenuTiers) {
		sInitScrollingMenuTier* tier = CharacterBuilderMenuTiers;
		do {
			m_menu.AddTier(*tier);
			i++;
			tier++;
		} while (i < NumCharacterBuilderMenuTiers);
	}
	i = 0;
	if (0 < NumCharacterBuilderMenuItems) {
		cScrollingMenu::sInitScrollingMenuItem* item = CharacterBuilderMenuItems;
		do {
			m_menu.AddItem(*item, 1);
			i++;
			item++;
		} while (i < NumCharacterBuilderMenuItems);
	}
	m_menu.SetFont(m_font);
	m_menu.EndBuild();
}

// FUNCTION: LEGORACERS2 0x4648c0
void cCharacterBuilderManager::SetUpMiniFig()
{
	if (m_miniFigSlot == -1) {
		m_miniFigSlot = FUN_inline_SecondaryManager()->GetMiniFig(m_miniFig);
	}
	cBodypartManager* db = gTheGameManager.m_pBodypartManager;
	m_firstTorsoID = db->m_torsoCount - 8;
	m_firstLegsID = db->m_legCount - 8;
	m_firstHeadID = db->m_headCount - 8;
	m_firstFaceID = db->m_faceGroupCount - 8;
	sCharacterInfo* sel = &gpGameData->m_storedCharacters[m_player];
	sCharacterInfo entry = *sel;
	int head = entry.m_headID - m_firstHeadID;
	int face = entry.m_faceID - m_firstFaceID;
	int selection2 = entry.m_torsoID - m_firstTorsoID;
	int selection3 = entry.m_legsID - m_firstLegsID;
	if (head < 0 || head >= 8) {
		head = 0;
	}
	if (face < 0 || face >= 8) {
		face = 0;
	}
	if (selection2 < 0 || selection2 >= 8) {
		selection2 = 0;
	}
	if (selection3 < 0 || selection3 >= 8) {
		selection3 = 0;
	}
	m_miniFig->PickHead(m_firstHeadID - 1);
	m_miniFig->PickFace(m_firstFaceID + face);
	m_miniFig->PickExpression(0);
	m_miniFig->PickTorso(m_firstTorsoID - 1, 0);
	m_miniFig->PickLegs(m_firstLegsID - 1);
	m_menu.SetDefaultSelection(0, face, 0);
	m_menu.SetDefaultSelection(1, head, 0);
	m_menu.SetDefaultSelection(2, selection2, 0);
	m_menu.SetDefaultSelection(3, selection3, 0);
	m_miniFig->ChangeMiniFigMode(3);
}

// FUNCTION: LEGORACERS2 0x464a60
void cCharacterBuilderManager::ReturnMiniFig()
{
	if (m_miniFigSlot != -1) {
		FUN_inline_SecondaryManager()->ReturnMiniFig(m_miniFig, m_miniFigSlot);
		m_miniFig = 0;
		m_miniFigSlot = -1;
	}
}

// FUNCTION: LEGORACERS2 0x464aa0
void cCharacterBuilderManager::SetUpLights()
{
	if (m_ambientLightSlot == -1) {
		m_ambientLightSlot = FUN_inline_SecondaryManager()->GetAmbientLight(m_ambientLight);
	}
	m_ambientLight->m_desc.m_colour = CharacterBuilderAmbLightCol;
	m_ambientLight->SetLightInfo();
	for (int i = 0; i < 2; i++) {
		sLightInit* def = &s_characterLights[i];
		if (m_directionalLightSlots[i] == -1) {
			m_directionalLightSlots[i] = FUN_inline_SecondaryManager()->GetDirectionalLight(m_directionalLights[i]);
			def->m_direction.Normalise();
			cDirectionalLight* light = m_directionalLights[i];
			light->m_ambient = def->m_ambient;
			light->m_diffuse = def->m_diffuse;
			light->m_specular = def->m_specular;
			light->m_direction = def->m_direction;
			light->SwitchLight(1);
			light->SetLightInfo();
		}
	}
}

// FUNCTION: LEGORACERS2 0x464bb0
void cCharacterBuilderManager::ReturnLights()
{
	for (int i = 1; i >= 0; i--) {
		if (m_directionalLightSlots[i] != -1) {
			FUN_inline_SecondaryManager()->ReturnDirectionalLight(m_directionalLights[i], m_directionalLightSlots[i]);
			m_directionalLightSlots[i] = -1;
			m_directionalLights[i] = 0;
		}
	}
	if (m_ambientLightSlot != -1) {
		FUN_inline_SecondaryManager()->ReturnAmbientLight(m_ambientLight, m_ambientLightSlot);
		m_ambientLightSlot = -1;
		m_ambientLight = 0;
	}
}

// FUNCTION: LEGORACERS2 0x464c20
void cCharacterBuilderManager::SetUpCamera()
{
	m_cameraSlot = FUN_inline_SecondaryManager()->GetCamera3D(m_camera);
	sDisplayOptions* display = gpDisplayChars;
	// The four factors must stay literals: a named constant would change the load order.
	float fw = (float) display->m_width;
	float fh = (float) display->m_height;
	int h = FloatToInt(fh * 0.634f);
	int w = FloatToInt(fw * 0.34f);
	int y = FloatToInt(fh * 0.338f);
	int x = FloatToInt(fw * 0.055f);
	m_camera->SetDimensions(cRect(x, y, w, h));
	m_camera->m_fov = 47.5f;
	m_camera->SetCameraActive();
	Vector up(0.0f, 1.0f, 0.0f);
	Vector target(0.0f, 0.5f, 0.0f);
	Vector eye(-0.8f, 1.3f, 2.4f);
	m_camera->PointAtThereFromHere(eye, target, up);
}

// FUNCTION: LEGORACERS2 0x464d30
void cCharacterBuilderManager::ReturnCamera()
{
	if (m_cameraSlot != -1) {
		FUN_inline_SecondaryManager()->ReturnCamera3D(m_camera, m_cameraSlot);
		m_camera = 0;
		m_cameraSlot = -1;
	}
}

// Slides the outgoing and incoming part previews along m_slideDirection and clips them to the frame. When the
// delay of a waiting slide ends, the selected part becomes the new preview.
// FUNCTION: LEGORACERS2 0x464d70
void cCharacterBuilderManager::DrawPartOverlays(float p_time)
{
	sPoint posA;
	posA.m_x = 0.58f;
	posA.m_y = k_unk0x532758 - CB_TILE_HEIGHT * 0.5f;
	sPoint posB = posA;
	if (m_slideTimeLeft > p_time) {
		m_slideTimeLeft = m_slideTimeLeft - p_time;
		float slide = m_slideTimeLeft * m_slideRate;
		switch (m_slideDirection) {
		case eSlideLeft:
			posA.m_x = k_unk0x532750 - slide * 0.245f;
			posB.m_x = (1.0f - slide) * 0.245f + posB.m_x;
			break;
		case eSlideRight:
			posA.m_x = slide * 0.245f + k_unk0x532750;
			posB.m_x = posB.m_x - (1.0f - slide) * 0.245f;
			break;
		case eSlideDown: {
			float gap = CB_TILE_HEIGHT;
			float step = ((k_unk0x53274c - gap) - (k_unk0x532758 - gap * 0.5f)) + gap;
			posA.m_y = step * slide + posA.m_y;
			posB.m_y = posB.m_y - (1.0f - slide) * step;
			break;
		}
		case eSlideUp: {
			float gap = CB_TILE_HEIGHT;
			float step = ((k_unk0x53274c - gap) - (k_unk0x532758 - gap * 0.5f)) + gap;
			posA.m_y = posA.m_y - step * slide;
			posB.m_y = (1.0f - slide) * step + posB.m_y;
			break;
		}
		}
	}
	else {
		posB.m_x = 0.825f;
	}
	m_partOverlay->SetPosition(posA);
	m_previousPartOverlay->SetPosition(posB);
	m_partOverlay->SetTexturePage(m_partPage);
	m_previousPartOverlay->SetTexturePage(m_previousPartPage);
	ClipOverlayToViewport(m_partOverlay);
	ClipOverlayToViewport(m_previousPartOverlay);
	if (m_slideDelayLeft > p_time) {
		m_slideDelayLeft = m_slideDelayLeft - p_time;
		if (m_slideDelayLeft < p_time) {
			m_slideDirection = m_nextSlideDirection;
			m_slideTimeLeft = m_slideDuration;
			m_previousPartPage = m_partPage;
			m_slideRate = 1.0f / m_slideDuration;
			sScrollingMenuItem selection;
			m_menu.GetCurrentSelection(selection);
			m_partPage = selection.m_texture;
		}
	}
}

// Fits one preview sprite into the frame: its position is clipped against the frame's edges (the
// texture coordinates follow) or the sprite is hidden when it is completely outside.
// FUNCTION: LEGORACERS2 0x464ff0
void cCharacterBuilderManager::ClipOverlayToViewport(cOverlay* p_sprite)
{
	cTextureUV uv0, uv1;
	sPoint pos, size;
	uv0.m_u = 0.0f;
	uv0.m_v = 1.0f;
	uv1.m_u = 1.0f;
	uv1.m_v = 0.0f;
	pos = p_sprite->GetPosition();
	size.m_x = 0.25f;
	size.m_y = CB_TILE_HEIGHT;
	float d;
	if (pos.m_x < k_unk0x532760) {
		d = k_unk0x532760 - pos.m_x;
		if (d > 0.25f) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv0.m_u = d * 4.0f;
		size.m_x = (1.0f - uv0.m_u) * 0.25f;
		pos.m_x = pos.m_x + d;
	} else if (pos.m_x > k_unk0x53275c) {
		d = pos.m_x - k_unk0x53275c;
		if (d > 0.25f) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv1.m_u = 1.0f - d * 4.0f;
		size.m_x = uv1.m_u * 0.25f;
	}
	if (pos.m_y < 0.338f) {
		d = 0.338f - pos.m_y;
		if (d > CB_TILE_HEIGHT) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv0.m_v = 1.0f - (1.0f / CB_TILE_HEIGHT) * d;
		size.m_y = size.m_y * uv0.m_v;
		pos.m_y = pos.m_y + d;
	} else {
		float limit = k_unk0x53274c - CB_TILE_HEIGHT;
		if (pos.m_y > limit) {
			d = pos.m_y - limit;
			if (d > CB_TILE_HEIGHT) {
				p_sprite->SetVisibility(0);
				return;
			}
			uv1.m_v = (1.0f / CB_TILE_HEIGHT) * d;
			size.m_y = (1.0f - uv1.m_v) * size.m_y;
		}
	}
	p_sprite->SetPosition(pos);
	p_sprite->SetSize(size);
	p_sprite->SetTexture(uv0, uv1, -1);
	p_sprite->SetVisibility(1);
}
// GLOBAL: LEGORACERS2 0x532724
static const float k_unk0x532724 = 0.1f;

// FUNCTION: LEGORACERS2 0x465210
void cCharacterBuilderManager::InitScrollingState(int p_direction, float p_duration)
{
	m_slideDelayLeft = k_unk0x532724;
	m_nextSlideDirection = p_direction;
	m_slideDuration = p_duration;
	m_applyPending = 1;
}


// FUNCTION: LEGORACERS2 0x465240
int cCharacterBuilderManager::SelectBodyPart(sScrollingMenuItem& p_item)
{
	int result = 5;
	switch (p_item.m_row) {
	case eBuilderHead:
		m_miniFig->SetNextBuilderAnim("CB_HEAD", 1.0f, 0);
		m_menu.MoveDown(-1);
		InitScrollingState(eSlideDown, cScrollingMenu::UP_DOWN_TIME);
		break;
	case eBuilderHat:
		m_miniFig->SetNextBuilderAnim("CB_HAT", 1.0f, 0);
		m_menu.MoveDown(-1);
		InitScrollingState(eSlideDown, cScrollingMenu::UP_DOWN_TIME);
		break;
	case eBuilderTorso:
		m_miniFig->SetNextBuilderAnim("CB_TORSO", 1.0f, 0);
		m_menu.MoveDown(-1);
		InitScrollingState(eSlideDown, cScrollingMenu::UP_DOWN_TIME);
		break;
	case eBuilderLegs:
		m_miniFig->SetNextBuilderAnim("CB_LEGS", 0.66f, 0);
		m_menu.MoveDown(-1);
		InitScrollingState(eSlideDown, cScrollingMenu::UP_DOWN_TIME);
		break;
	case eBuilderConfirm:
		switch (p_item.m_id) {
		case eConfirmAccept:
			result = 0;
			m_miniFig->SetNextBuilderAnim("CB_FINISHED", 1.0f, 0);
			m_finishedTime = 0;
			break;
		case eConfirmRedo:
			result = 2;
			m_menu.MoveDown(-1);
			InitScrollingState(eSlideDown, cScrollingMenu::UP_DOWN_TIME);
			m_menu.SetDefaultSelection(4, 0, 0);
			m_step = eBuilderHead;
			goto done;
		default:
			goto done;
		}
		break;
	default:
		goto done;
	}
	m_step++;
done:
	gTheGameManager.m_pNPCTextManager->StartNPCText(tNPCTypeSparky, tNPCTextCharacterBuilder, -1.0f, m_player);
	return result;
}

// FUNCTION: LEGORACERS2 0x4653b0
void cCharacterBuilderManager::ApplyBodyPart(sScrollingMenuItem& p_item)
{
	int part;
	switch (p_item.m_row) {
	case eBuilderHead:
		part = m_firstFaceID + p_item.m_id;
		m_miniFig->PickFace(part);
		m_miniFig->PickExpression(0);
		m_character.m_faceID = part;
		m_male = p_item.m_id < 5;
		return;
	case eBuilderHat:
		part = m_firstHeadID + p_item.m_id;
		m_miniFig->PickHead(part);
		m_miniFig->PickFace(m_character.m_faceID);
		m_miniFig->PickExpression(0);
		m_character.m_headID = part;
		return;
	case eBuilderTorso:
		part = m_firstTorsoID + p_item.m_id;
		m_miniFig->PickTorso(part, 0);
		m_character.m_torsoID = part;
		return;
	case eBuilderLegs:
		part = m_firstLegsID + p_item.m_id;
		m_miniFig->PickLegs(part);
		m_character.m_legsID = part;
	}
}
