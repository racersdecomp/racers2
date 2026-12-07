#include "speedconv.h"
#include "gamestatics.h"
#include "unk463b60.h"

#include "carbuilderentry.h"
#include "factoryrefs.h"
#include "maths.h"
#include "profile.h"
#include "vec3init.h"

// Unit 0x463b60 - 0x4654b0. 0x463b60 / 0x463b70 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x463b80 ... 0x463ca0) are dynamic initialisers of the globals
// below.

// GLOBAL: LEGORACERS2 0x532730
static const float k_unk0x532730 = 0.9f;

// GLOBAL: LEGORACERS2 0x570d80
static float g_unk0x570d80 = k_unk0x532730 - 0.05f;

// GLOBAL: LEGORACERS2 0x570d00
static sUnk0x44e420Desc g_unk0x570d00(0, 5, 0, 0, 0, NoName);

// GLOBAL: LEGORACERS2 0x570cf8
static sColor g_unk0x570cf8(0x96, 0x96, 0x96, 0xff);

// The two lights of the builder scene. The original builds each colour and the direction as a by-value
// temporary (stack stores, then copies) and hands them to an inline constructor, so the table gets the
// dynamic initialiser 0x463ca0 (compiler-generated, paired by tools/initpairs.py; same shape as the car
// builder's lights 0x4677c0 in carbuilderscreen.cpp).

struct sCharLight : public sUnk0x570d88 {
	sCharLight(const sVec4& p_a, const sVec4& p_b, const sVec4& p_c, const Vector& p_dir)
	{
		*(sVec4*) &m_diffuse = p_a;
		*(sVec4*) &m_specular = p_b;
		*(sVec4*) &m_ambient = p_c;
		*(Vector*) &m_direction = p_dir;
	}
};

// The name (D10 bucket 0x32d, after NoName 0x2ec) puts this array last in the unit's .bss as in the
// original (it ends at 0x570e08 = carbuilderscreen's chassis table; 0x464aa0 loop end).
// GLOBAL: LEGORACERS2 0x570d88
static sCharLight s_characterLights[2] = {
	sCharLight(sVec4(0.5f, 0.5f, 0.5f, 1.0f), sVec4(1.0f, 1.0f, 1.0f, 1.0f),
		sVec4(1.0f, 1.0f, 1.0f, 1.0f), Vector(1.0f, -1.0f, 0.0f)),
	sCharLight(sVec4(0.7f, 0.7f, 0.7f, 1.0f), sVec4(1.0f, 1.0f, 1.0f, 1.0f),
		sVec4(1.0f, 1.0f, 1.0f, 1.0f), Vector(-1.0f, 1.0f, -1.0f))
};

// The rows and items of the character builder menu (cCharacterBuilderManager::BuildScrollingMenu).
// GLOBAL: LEGORACERS2 0x544b98
sUnk0x544b98 g_unk0x544b98[5] = {
	{ 0, -1, 83, 1 },
	{ 1, 0, 84, 1 },
	{ 2, 1, 85, 1 },
	{ 3, 2, 86, 1 },
	{ 4, 3, 87, 0 },
};

// GLOBAL: LEGORACERS2 0x544be8
int g_unk0x544be8 = 5;

// GLOBAL: LEGORACERS2 0x544bf0
sUnk0x544bf0 g_unk0x544bf0[34] = {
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
int g_unk0x5454f8 = 34;

// FUNCTION: LEGORACERS2 0x463ec0
cCharacterBuilderManager::cCharacterBuilderManager()
	: m_unk0x00(-1), m_unk0x410(0x28)
{
	m_unk0x2720 = -1;
	m_unk0x2728 = -1;
	m_unk0x2730 = -1;
	m_unk0x2798 = 0;
	m_unk0x279c = 0;
	m_unk0x27a0 = 0;
	m_unk0x27a4 = 0;
	for (int i = 0; i < 2; i++) {
		m_unk0x273c[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x463f20
cCharacterBuilderManager::~cCharacterBuilderManager()
{
}

// The icon table of the builder screen (25 sprites: pegs, logo parts, arrows...).
// GLOBAL: LEGORACERS2 0x543f50
sIconDesc g_unk0x543f50[25] = {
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
int g_unk0x5445f4 = 25;

extern const float c_unk0x5326b8; // 0x5326b8 (4 / 3), defined in scrollingmenu.cpp
// The height of one quarter-screen-wide square tile (aspect * 0.25), a named quantity of the original: every one of
// its 10 uses in this file is written through it. Evidence (psv2): the old explicit form kept otherwise redundant
// parens at 4 sites (`k - (c * 0.25f)`, `(c * 0.25f) * 0.5f`), and the macro at all 10 sites puts the whole unit at
// 100% exact (0x463f40 99.46 -> 100; its sprite rect argument is the one site where the macro's layer is visible).
#define CB_TILE_HEIGHT (c_unk0x5326b8 * 0.25f)
extern const float c_unk0x5326c0; // 0x5326c0 (0.3), defined in scrollingmenu.cpp
extern const float c_unk0x5326c4; // 0x5326c4 (0.4), defined in scrollingmenu.cpp

static inline cOverlay* CbCreateSprite(sOverlaySpriteDesc* p_desc)
{
	return g_overlayManager.GetOverlay(p_desc);
}

static inline cOverlay* CbSprite(cOverlay* p_sprite)
{
	return p_sprite;
}

static inline cUnk0x549dfcB* CbTextures()
{
	return (cUnk0x549dfcB*) gpRenderer;
}

// Sets the screen up: the sprite list, the scrolling menu, five texts, two sprites for the side bars and
// the red peg texture.
// FUNCTION: LEGORACERS2 0x463f40
void cCharacterBuilderManager::Initialise(int p_font)
{
	m_unk0x08 = p_font;
	m_unk0x0c.Build(g_unk0x543f50, g_unk0x5445f4);
	BuildScrollingMenu();
	m_unk0x2770 = m_unk0x08;
	sOverlayTextDesc textDesc;
	textDesc.m_font = (cFont*) m_unk0x08;
	textDesc.m_scale = 0.71428573f;
	m_unk0x2774 = g_overlayManager.GetTextString(&textDesc, -1);
	m_unk0x2774->SetLayer(6);
	m_unk0x2778 = g_overlayManager.GetTextString(&textDesc, -1);
	m_unk0x2778->SetLayer(5);
	m_unk0x2778->SetColour((unsigned int*) &sColor(0, 0, 0, 0x80));
	m_unk0x277c = g_overlayManager.GetTextString(&textDesc, -1);
	m_unk0x277c->SetLayer(6);
	m_unk0x2780 = g_overlayManager.GetTextString(&textDesc, -1);
	m_unk0x2780->SetLayer(5);
	m_unk0x2780->SetColour((unsigned int*) &sColor(0, 0, 0, 0x80));
	textDesc.m_scale = 0.6857143f;
	m_unk0x2784 = g_overlayManager.GetTextString(&textDesc, -1);
	m_unk0x2784->SetPosition(&sVec2(0.225f, 0.9f), -1);
	m_unk0x2784->SetLayer(6);
	m_unk0x2784->SetScale(0.6857143f);
	sOverlaySpriteDesc spriteDesc;
	*(sColor*) &spriteDesc.m_mat.m_color = sColor(0xff, 0xff, 0xff, 0xff);
	spriteDesc.m_rect[0] = sVec2(0.0f, 0.0f);
	// oa1: the original stores m_mode and m_unk0x44 after the other constructor zeros: they are set again here
	// (c2 drops the constructor's dead stores).
	spriteDesc.m_mode = 0;
	spriteDesc.m_unk0x44 = 0;
	spriteDesc.m_mat.m_texture = -1;
	spriteDesc.m_rect[1] = sVec2(0.25f, CB_TILE_HEIGHT);
	m_unk0x275c = g_overlayManager.GetOverlay(&spriteDesc);
	m_unk0x2760 = g_overlayManager.GetOverlay(&spriteDesc);
	m_unk0x275c->SetLayer(6);
	m_unk0x2760->SetLayer(6);
	m_unk0x276c = CbTextures()->LoadTexture("Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0, -1, 1, 1);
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
				input.MergeControlData(p_input->GetEdgeControlData(i));
			}
		}
	}

	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor) {
		cursor->SetCursorActive(0);
	}

	DrawPartOverlays(p_time);
	if (m_unk0x00 != 5) {
		cScrollingMenu* menu = &m_unk0x410;
		if (menu->FUN_00461de0(p_time)) {
			sMenuSelection selection;
			menu->GetCurrentSelection(&selection);
			if (m_unk0x27ac) {
				m_unk0x27ac = 0;
				ApplyBodyPart((sUnk0x4653b0Msg*) &selection);
			}

			int select = input.m_pressed & 1;
			int nav = 0;
			if (select == 0) {
				if (input.AxesBits & 1) {
					nav = 1;
				}
				else if (input.AxesBits & 2) {
					nav = 2;
				}
				else if (cursor && cursor->m_enabled) {
					switch (menu->CheckMouseActivation(cursor)) {
					case 1:
						nav = 1;
						break;
					case 2:
						nav = 2;
						break;
					case 3:
						select = 1;
						break;
					}
				}
			}

			if (nav == 1) {
				if (menu->MoveLeft()) {
					InitScrollingState(1, c_unk0x5326c0);
					idx = 3;
				}
			}
			else if (nav == 2) {
				if (menu->MoveRight()) {
					InitScrollingState(2, c_unk0x5326c0);
					idx = 3;
				}
			}
			else if (select) {
				idx = SelectBodyPart((sUnk0x4653b0Msg*) &selection);
			}
			else if (input.m_pressed & 0x202) {
				idx = 2;
				if (selection.m_row != 0) {
					menu->MoveUp();
					InitScrollingState(3, c_unk0x5326c4);
					m_unk0x00--;
					g_unk0x554490->FUN_0045faf0(0, idx, -1.0f, m_unk0x04);
				}
				else {
					result = -1;
				}
			}
		}
	}
	else {
		m_unk0x27b0 = p_time + m_unk0x27b0;
		if (m_unk0x27b0 > 5.0f || (input.m_pressed & 1)) {
			result = 1;
			sGfPlayer* player = GfPlayer(m_unk0x04);
			sCharacterInfo* choice = (sCharacterInfo*) &m_unk0x2798;
			player->m_color = *choice;
			*(int*) &player->m_unk0x334[0] = m_unk0x27a8;
			int who = m_unk0x04;
			*((sCharacterInfo*) ((char*) gpGameData + 0x7f6c) + who) = *choice;
			*(int*) ((char*) gpGameData + m_unk0x04 * 4 + 0x7f8c) = who + 8;
		}
	}

	if (idx != -1) {
		cSoundVoice* sound = g_unk0x554470->m_unk0x154[idx];
		if (sound) {
			sound->VTable0x34();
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

// Starts the screen for player p_player: shows the sprites, builds the character, selects the first
// item and lays the five texts out around the 3D view.
// FUNCTION: LEGORACERS2 0x4644d0
void cCharacterBuilderManager::Begin(int p_player)
{
	m_unk0x00 = 0;
	m_unk0x04 = p_player;
	g_unk0x554490->FUN_0045faf0(0, 2, -1.0f, p_player);
	m_unk0x0c.Show();
	SetUpCamera();
	SetUpLights();
	SetUpMiniFig();
	m_unk0x410.Show(m_unk0x276c, 0);
	m_unk0x275c->SetVisibility(1);
	m_unk0x274c = 0;
	sMenuSelection selection;
	m_unk0x410.GetCurrentSelection(&selection);
	m_unk0x2764 = selection.m_unk0x0c;
	m_unk0x2768 = -1;
	m_unk0x275c->SetTexturePage(selection.m_unk0x0c);
	DrawPartOverlays(0);
	m_unk0x2774->FUN_004b3b10(0x396, 10, 0);
	m_unk0x2778->FUN_004b3b10(0x396, 10, 0);
	m_unk0x277c->FUN_004b3b10(0x397, 10, 0);
	m_unk0x2780->FUN_004b3b10(0x397, 10, 0);
	float firstWidth = m_unk0x2774->m_width;
	float secondWidth = m_unk0x277c->m_width;
	float x = firstWidth * 0.5f + (k_unk0x532730 - secondWidth);
	if (x > g_unk0x570d80) {
		x = g_unk0x570d80;
	}
	float minX = firstWidth + k_unk0x532734;
	if (x < minX) {
		x = minX;
	}
	sVec2 pos;
	pos.m_x = x;
	float y = k_unk0x532728;
	pos.m_y = y;
	m_unk0x2774->SetPosition(&pos, -1);
	pos.m_x = k_unk0x532738 + x;
	pos.m_y = k_unk0x532738 + k_unk0x532728;
	m_unk0x2778->SetPosition(&pos, -1);
	float posX = k_unk0x532730;
	pos.m_x = posX;
	float posY = k_unk0x53272c;
	pos.m_y = posY;
	m_unk0x277c->SetPosition(&pos, -1);
	pos.m_x = k_unk0x532738 + k_unk0x532730;
	pos.m_y = k_unk0x53272c + k_unk0x532738;
	m_unk0x2780->SetPosition(&pos, -1);
	m_unk0x2784->FUN_004b3980((const wchar_t*) ((char*) gpGameData + m_unk0x04 * 0x14 + 4), 9, 0);
	m_unk0x27ac = 1;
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
	m_unk0x00 = -1;
	cUnk0x554490* mgr = g_unk0x554490;
	if (!mgr->m_id) {
		mgr->FUN_00460050(0);
	}
	m_unk0x0c.Hide();
	m_unk0x410.Hide();
	ReturnMiniFig();
	ReturnLights();
	ReturnCamera();
	m_unk0x275c->SetVisibility(0);
	m_unk0x2760->SetVisibility(0);
	m_unk0x2774->FUN_004b3b10(-1, 0, 0);
	m_unk0x2778->FUN_004b3b10(-1, 0, 0);
	m_unk0x277c->FUN_004b3b10(-1, 0, 0);
	m_unk0x2780->FUN_004b3b10(-1, 0, 0);
	m_unk0x2784->FUN_004b3b10(-1, 0, 0);
	m_unk0x00 = -1;
}

// FUNCTION: LEGORACERS2 0x4647c0
void cCharacterBuilderManager::Destroy()
{
	m_unk0x2784->Free();
	m_unk0x2780->Free();
	m_unk0x277c->Free();
	m_unk0x2778->Free();
	m_unk0x2774->Free();
	m_unk0x0c.Destroy();
	m_unk0x410.Destroy();
	m_unk0x275c->Free();
	m_unk0x2760->Free();
	((cUnk0x549dfcB*) gpRenderer)->UnloadTexture(m_unk0x276c, 1);
}

// FUNCTION: LEGORACERS2 0x464840
void cCharacterBuilderManager::BuildScrollingMenu()
{
	m_unk0x410.BeginBuild();
	int i = 0;
	if (0 < g_unk0x544be8) {
		sUnk0x544b98* tier = g_unk0x544b98;
		do {
			m_unk0x410.AddTier(tier);
			i++;
			tier++;
		} while (i < g_unk0x544be8);
	}
	i = 0;
	if (0 < g_unk0x5454f8) {
		sUnk0x544bf0* item = g_unk0x544bf0;
		do {
			m_unk0x410.AddItem(item, 1);
			i++;
			item++;
		} while (i < g_unk0x5454f8);
	}
	m_unk0x410.SetFont((cFont*) m_unk0x08);
	m_unk0x410.EndBuild();
}

// FUNCTION: LEGORACERS2 0x4648c0
void cCharacterBuilderManager::SetUpMiniFig()
{
	if (m_unk0x2720 == -1) {
		m_unk0x2720 = FUN_inline_Unk554470()->GetMiniFig(&m_unk0x271c);
	}
	cBodypartManager* db = g_unk0x554494;
	m_unk0x2788 = db->m_unk0x460 - 8;
	m_unk0x278c = db->m_unk0x468 - 8;
	m_unk0x2790 = db->m_unk0x458 - 8;
	m_unk0x2794 = db->m_unk0x470 - 8;
	sUnk0x53e3bcEntry* sel = (sUnk0x53e3bcEntry*) ((char*) gpGameData + 0x7f6c) + m_unk0x04;
	sUnk0x53e3bcEntry entry = *sel;
	int head = entry.m_unk0x00 - m_unk0x2790;
	int face = entry.m_unk0x04 - m_unk0x2794;
	int selection2 = entry.m_unk0x08 - m_unk0x2788;
	int selection3 = entry.m_unk0x0c - m_unk0x278c;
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
	((cUnk0x1f4Obj*) m_unk0x271c)->PickHead(m_unk0x2790 - 1);
	((cUnk0x1f4Obj*) m_unk0x271c)->PickFace(m_unk0x2794 + face);
	((cUnk0x1f4Obj*) m_unk0x271c)->PickExpression(0);
	((cUnk0x1f4Obj*) m_unk0x271c)->PickTorso(m_unk0x2788 - 1, 0);
	((cUnk0x1f4Obj*) m_unk0x271c)->PickLegs(m_unk0x278c - 1);
	m_unk0x410.SetDefaultSelection(0, face, 0);
	m_unk0x410.SetDefaultSelection(1, head, 0);
	m_unk0x410.SetDefaultSelection(2, selection2, 0);
	m_unk0x410.SetDefaultSelection(3, selection3, 0);
	((cUnk0x1f4Obj*) m_unk0x271c)->ChangeMiniFigMode(3);
}

// FUNCTION: LEGORACERS2 0x464a60
void cCharacterBuilderManager::ReturnMiniFig()
{
	if (m_unk0x2720 != -1) {
		FUN_inline_Unk554470()->ReturnMiniFig(&m_unk0x271c, m_unk0x2720);
		m_unk0x271c = 0;
		m_unk0x2720 = -1;
	}
}

// FUNCTION: LEGORACERS2 0x464aa0
void cCharacterBuilderManager::SetUpLights()
{
	if (m_unk0x2730 == -1) {
		m_unk0x2730 = FUN_inline_Unk554470()->GetAmbientLight(&m_unk0x272c);
	}
	((cUnk0x429220*) m_unk0x272c)->m_ambient = g_unk0x570cf8;
	((cUnk0x429220*) m_unk0x272c)->FUN_004bedb0();
	sUnk0x570d88* def = s_characterLights;
	int i = 0;
	for (; (int) &def->m_direction < (int) &s_characterLights[2].m_direction; def++, i++) {
		if (m_unk0x273c[i] == -1) {
			m_unk0x273c[i] = FUN_inline_Unk554470()->GetDirectionalLight(&m_unk0x2734[i]);
			def->m_direction.Normalise();
			cUnk0x4292a0* light = (cUnk0x4292a0*) m_unk0x2734[i];
			light->m_params.m_diffuse = def->m_diffuse;
			light->m_params.m_specular = def->m_specular;
			light->m_params.m_ambient = def->m_ambient;
			light->m_params.m_direction = def->m_direction;
			((cUnk0x4bed30*) &light->m_params)->FUN_004bed30(1);
			light->FUN_004bef60();
		}
	}
}

// FUNCTION: LEGORACERS2 0x464bb0
void cCharacterBuilderManager::ReturnLights()
{
	for (int i = 1; i >= 0; i--) {
		if (m_unk0x273c[i] != -1) {
			FUN_inline_Unk554470()->ReturnDirectionalLight(&m_unk0x2734[i], m_unk0x273c[i]);
			m_unk0x273c[i] = -1;
			m_unk0x2734[i] = 0;
		}
	}
	if (m_unk0x2730 != -1) {
		FUN_inline_Unk554470()->ReturnAmbientLight(&m_unk0x272c, m_unk0x2730);
		m_unk0x2730 = -1;
		m_unk0x272c = 0;
	}
}

// Rounds with the FPU's rounding mode (hand-written fistp, hence the ebp frames).
static inline int FUN_inline_Round(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// FUNCTION: LEGORACERS2 0x464c20
void cCharacterBuilderManager::SetUpCamera()
{
	m_unk0x2728 = FUN_inline_Unk554470()->GetCamera3D(&m_unk0x2724);
	sDisplayOptions* display = gpDisplayChars;
	// The four factors are literals: a named constant global would be loaded first (fx4 FX-N3).
	float fw = (float) display->m_width;
	float fh = (float) display->m_height;
	int h = FUN_inline_Round(fh * 0.634f);
	int w = FUN_inline_Round(fw * 0.34f);
	int y = FUN_inline_Round(fh * 0.338f);
	int x = FUN_inline_Round(fw * 0.055f);
	((cUnk0x4ba810*) m_unk0x2724)->SetDimensions(sUnk0x4ba810Rect(x, y, w, h));
	((cUnk0x4ba810*) m_unk0x2724)->m_fov = 47.5f;
	((cUnk0x4ba810*) m_unk0x2724)->SetCameraActive();
	Vector up(0.0f, 1.0f, 0.0f);
	Vector target(0.0f, 0.5f, 0.0f);
	Vector eye(-0.8f, 1.3f, 2.4f);
	((cUnk0x4ba810*) m_unk0x2724)->PointAtThereFromHere(eye, target, up);
}

// FUNCTION: LEGORACERS2 0x464d30
void cCharacterBuilderManager::ReturnCamera()
{
	if (m_unk0x2728 != -1) {
		FUN_inline_Unk554470()->ReturnCamera3D(&m_unk0x2724, m_unk0x2728);
		m_unk0x2724 = 0;
		m_unk0x2728 = -1;
	}
}

// Slides the two preview sprites (the item that goes out and the one that comes in) along the
// direction m_unk0x2744 (1 / 2 left / right, 3 / 4 down / up) and clips them to the frame. When the
// time is up and a change is waiting, the next item takes over.
// FUNCTION: LEGORACERS2 0x464d70
void cCharacterBuilderManager::DrawPartOverlays(float p_time)
{
	sVec2 posA;
	posA.m_x = 0.58f;
	posA.m_y = k_unk0x532758 - CB_TILE_HEIGHT * 0.5f;
	sVec2 posB = posA;
	if (m_unk0x274c > p_time) {
		m_unk0x274c = m_unk0x274c - p_time;
		float slide = m_unk0x274c * m_unk0x2754;
		switch (m_unk0x2744) {
		case 1:
			posA.m_x = k_unk0x532750 - slide * 0.245f;
			posB.m_x = (1.0f - slide) * 0.245f + posB.m_x;
			break;
		case 2:
			posA.m_x = slide * 0.245f + k_unk0x532750;
			posB.m_x = posB.m_x - (1.0f - slide) * 0.245f;
			break;
		case 4: {
			float gap = CB_TILE_HEIGHT;
			float step = ((k_unk0x53274c - gap) - (k_unk0x532758 - gap * 0.5f)) + gap;
			posA.m_y = step * slide + posA.m_y;
			posB.m_y = posB.m_y - (1.0f - slide) * step;
			break;
		}
		case 3: {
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
	m_unk0x275c->SetPosition(&posA);
	m_unk0x2760->SetPosition(&posB);
	m_unk0x275c->SetTexturePage(m_unk0x2764);
	m_unk0x2760->SetTexturePage(m_unk0x2768);
	ClipOverlayToViewport(m_unk0x275c);
	ClipOverlayToViewport(m_unk0x2760);
	if (m_unk0x2758 > p_time) {
		m_unk0x2758 = m_unk0x2758 - p_time;
		if (m_unk0x2758 < p_time) {
			m_unk0x2744 = m_unk0x2748;
			m_unk0x274c = m_unk0x2750;
			m_unk0x2768 = m_unk0x2764;
			m_unk0x2754 = 1.0f / m_unk0x2750;
			sMenuSelection selection;
			m_unk0x410.GetCurrentSelection(&selection);
			m_unk0x2764 = selection.m_unk0x0c;
		}
	}
}

// Fits one preview sprite into the frame: its position is clipped against the frame's edges (the
// texture coordinates follow) or the sprite is hidden when it is completely outside.
// FUNCTION: LEGORACERS2 0x464ff0
void cCharacterBuilderManager::ClipOverlayToViewport(cOverlay* p_sprite)
{
	sVec2 uv0, uv1, pos, size;
	uv0.m_x = 0.0f;
	uv0.m_y = 1.0f;
	uv1.m_x = 1.0f;
	uv1.m_y = 0.0f;
	pos = p_sprite->m_desc.m_rect[0];
	size.m_x = 0.25f;
	size.m_y = CB_TILE_HEIGHT;
	float d;
	if (pos.m_x < k_unk0x532760) {
		d = k_unk0x532760 - pos.m_x;
		if (d > 0.25f) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv0.m_x = d * 4.0f;
		size.m_x = (1.0f - uv0.m_x) * 0.25f;
		pos.m_x = pos.m_x + d;
	} else if (pos.m_x > k_unk0x53275c) {
		d = pos.m_x - k_unk0x53275c;
		if (d > 0.25f) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv1.m_x = 1.0f - d * 4.0f;
		size.m_x = uv1.m_x * 0.25f;
	}
	if (pos.m_y < 0.338f) {
		d = 0.338f - pos.m_y;
		if (d > CB_TILE_HEIGHT) {
			p_sprite->SetVisibility(0);
			return;
		}
		uv0.m_y = 1.0f - (1.0f / CB_TILE_HEIGHT) * d;
		size.m_y = size.m_y * uv0.m_y;
		pos.m_y = pos.m_y + d;
	} else {
		float limit = k_unk0x53274c - CB_TILE_HEIGHT;
		if (pos.m_y > limit) {
			d = pos.m_y - limit;
			if (d > CB_TILE_HEIGHT) {
				p_sprite->SetVisibility(0);
				return;
			}
			uv1.m_y = (1.0f / CB_TILE_HEIGHT) * d;
			size.m_y = (1.0f - uv1.m_y) * size.m_y;
		}
	}
	p_sprite->SetPosition(&pos);
	p_sprite->SetSize(&size);
	p_sprite->SetTexture(&uv0, &uv1, -1);
	p_sprite->SetVisibility(1);
}
// GLOBAL: LEGORACERS2 0x532724
static const float k_unk0x532724 = 0.1f;

// FUNCTION: LEGORACERS2 0x465210
void cCharacterBuilderManager::InitScrollingState(int p_a, float p_b)
{
	m_unk0x2758 = k_unk0x532724;
	m_unk0x2748 = p_a;
	m_unk0x2750 = p_b;
	m_unk0x27ac = 1;
}

extern const float c_unk0x5326c4; // 0x5326c4 (0.4), defined in scrollingmenu.cpp

// FUNCTION: LEGORACERS2 0x465240
int cCharacterBuilderManager::SelectBodyPart(sUnk0x4653b0Msg* p_msg)
{
	int result = 5;
	switch (p_msg->m_type) {
	case 0:
		((cUnk0x1f4Obj*) m_unk0x271c)->SetNextBuilderAnim("CB_HEAD", 1.0f, 0);
		m_unk0x410.MoveDown(-1);
		InitScrollingState(4, c_unk0x5326c4);
		break;
	case 1:
		((cUnk0x1f4Obj*) m_unk0x271c)->SetNextBuilderAnim("CB_HAT", 1.0f, 0);
		m_unk0x410.MoveDown(-1);
		InitScrollingState(4, c_unk0x5326c4);
		break;
	case 2:
		((cUnk0x1f4Obj*) m_unk0x271c)->SetNextBuilderAnim("CB_TORSO", 1.0f, 0);
		m_unk0x410.MoveDown(-1);
		InitScrollingState(4, c_unk0x5326c4);
		break;
	case 3:
		((cUnk0x1f4Obj*) m_unk0x271c)->SetNextBuilderAnim("CB_LEGS", 0.66f, 0);
		m_unk0x410.MoveDown(-1);
		InitScrollingState(4, c_unk0x5326c4);
		break;
	case 4:
		switch (p_msg->m_value) {
		case 0:
			result = 0;
			((cUnk0x1f4Obj*) m_unk0x271c)->SetNextBuilderAnim("CB_FINISHED", 1.0f, 0);
			m_unk0x27b0 = 0;
			break;
		case 1:
			result = 2;
			m_unk0x410.MoveDown(-1);
			InitScrollingState(4, c_unk0x5326c4);
			m_unk0x410.SetDefaultSelection(4, 0, 0);
			m_unk0x00 = 0;
			goto done;
		default:
			goto done;
		}
		break;
	default:
		goto done;
	}
	m_unk0x00++;
done:
	g_unk0x554490->FUN_0045faf0(0, 2, -1.0f, m_unk0x04);
	return result;
}

// FUNCTION: LEGORACERS2 0x4653b0
void cCharacterBuilderManager::ApplyBodyPart(sUnk0x4653b0Msg* p_msg)
{
	int part;
	switch (p_msg->m_type) {
	case 0:
		part = m_unk0x2794 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->PickFace(part);
		((cUnk0x1f4Obj*) m_unk0x271c)->PickExpression(0);
		m_unk0x279c = part;
		m_unk0x27a8 = p_msg->m_value < 5;
		return;
	case 1:
		part = m_unk0x2790 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->PickHead(part);
		((cUnk0x1f4Obj*) m_unk0x271c)->PickFace(m_unk0x279c);
		((cUnk0x1f4Obj*) m_unk0x271c)->PickExpression(0);
		m_unk0x2798 = part;
		return;
	case 2:
		part = m_unk0x2788 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->PickTorso(part, 0);
		m_unk0x27a0 = part;
		return;
	case 3:
		part = m_unk0x278c + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->PickLegs(part);
		m_unk0x27a4 = part;
	}
}
