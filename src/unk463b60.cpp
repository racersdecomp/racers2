#include "unk463b60.h"

#include "carbuilderentry.h"
#include "factoryrefs.h"
#include "maths.h"
#include "profile.h"
#include "vec3init.h"

// Unit 0x463b60 - 0x4654b0. 0x463b60 / 0x463b70 are the maths.h initialiser; the following
// 5-byte-thunk + initialiser pairs (0x463b80 ... 0x463ca0) are dynamic initialisers of the globals
// below.

// GLOBAL: LEGORACERS2 0x570d68
static sName24 g_unk0x570d68 = sName24("noname");

// GLOBAL: LEGORACERS2 0x545b3c
static const float k_unk0x545b3c = 0.5f;

// GLOBAL: LEGORACERS2 0x532720
static const float k_unk0x532720 = 0.25f;

// GLOBAL: LEGORACERS2 0x532730
static const float k_unk0x532730 = 0.9f;

// GLOBAL: LEGORACERS2 0x570cf0
static float g_unk0x570cf0 = 1.0f / k_unk0x545b3c;

// GLOBAL: LEGORACERS2 0x570cf4
static float g_unk0x570cf4 = 1.0f / k_unk0x532720;

// GLOBAL: LEGORACERS2 0x570d80
static float g_unk0x570d80 = k_unk0x532730 - 0.05f;

// GLOBAL: LEGORACERS2 0x570d00
static sUnk0x44e420Desc g_unk0x570d00(0, 5, 0, 0, 0, g_unk0x570d68);

// GLOBAL: LEGORACERS2 0x570cf8
static sColor g_unk0x570cf8(0x96, 0x96, 0x96, 0xff);

// The two lights of the builder scene. The original builds each colour and the direction as a by-value
// temporary (stack stores, then copies) and hands them to an inline constructor, so the table gets the
// dynamic initialiser 0x463ca0 (compiler-generated, paired by tools/initpairs.py; same shape as the car
// builder's lights 0x4677c0 in carbuilderscreen.cpp).
struct sCharLightVec4 : public sVec4 {
	sCharLightVec4(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

struct sCharLight : public sUnk0x570d88 {
	sCharLight(const sVec4& p_a, const sVec4& p_b, const sVec4& p_c, const sVec3& p_dir)
	{
		*(sVec4*) &m_diffuse = p_a;
		*(sVec4*) &m_specular = p_b;
		*(sVec4*) &m_ambient = p_c;
		*(sVec3*) &m_direction = p_dir;
	}
};

// GLOBAL: LEGORACERS2 0x570d88
static sCharLight g_unk0x570d88[2] = {
	sCharLight(sCharLightVec4(0.5f, 0.5f, 0.5f, 1.0f), sCharLightVec4(1.0f, 1.0f, 1.0f, 1.0f),
		sCharLightVec4(1.0f, 1.0f, 1.0f, 1.0f), sVec3Init(1.0f, -1.0f, 0.0f)),
	sCharLight(sCharLightVec4(0.7f, 0.7f, 0.7f, 1.0f), sCharLightVec4(1.0f, 1.0f, 1.0f, 1.0f),
		sCharLightVec4(1.0f, 1.0f, 1.0f, 1.0f), sVec3Init(-1.0f, 1.0f, -1.0f))
};

// The rows and items of the character builder menu (cCharacterBuilderManager::FUN_00464840).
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
extern const float c_unk0x5326c0; // 0x5326c0 (0.3), defined in scrollingmenu.cpp
extern const float c_unk0x5326c4; // 0x5326c4 (0.4), defined in scrollingmenu.cpp

static inline cOverlay* CbCreateSprite(sOverlaySpriteDesc* p_desc)
{
	return g_overlayManager.FUN_004b33b0(p_desc);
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
void cCharacterBuilderManager::FUN_00463f40(int p_font)
{
	m_unk0x08 = p_font;
	m_unk0x0c.FUN_00460690(g_unk0x543f50, g_unk0x5445f4);
	FUN_00464840();
	m_unk0x2770 = m_unk0x08;
	sOverlayTextDesc textDesc;
	textDesc.m_font = (cFont*) m_unk0x08;
	textDesc.m_scale = 0.71428573f;
	m_unk0x2774 = g_overlayManager.FUN_004b3470(&textDesc, -1);
	m_unk0x2774->FUN_004b3e10(6);
	m_unk0x2778 = g_overlayManager.FUN_004b3470(&textDesc, -1);
	m_unk0x2778->FUN_004b3e10(5);
	m_unk0x2778->FUN_004b3df0((unsigned int*) &sColor(0, 0, 0, 0x80));
	m_unk0x277c = g_overlayManager.FUN_004b3470(&textDesc, -1);
	m_unk0x277c->FUN_004b3e10(6);
	m_unk0x2780 = g_overlayManager.FUN_004b3470(&textDesc, -1);
	m_unk0x2780->FUN_004b3e10(5);
	m_unk0x2780->FUN_004b3df0((unsigned int*) &sColor(0, 0, 0, 0x80));
	textDesc.m_scale = 0.6857143f;
	m_unk0x2784 = g_overlayManager.FUN_004b3470(&textDesc, -1);
	m_unk0x2784->FUN_004b3d40(&sVec2(0.225f, 0.9f), -1);
	m_unk0x2784->FUN_004b3e10(6);
	m_unk0x2784->FUN_004b3e50(0.6857143f);
	sOverlaySpriteDesc spriteDesc;
	*(sColor*) &spriteDesc.m_mat.m_color = sColor(0xff, 0xff, 0xff, 0xff);
	spriteDesc.m_rect[0] = sVec2(0.0f, 0.0f);
	spriteDesc.m_mat.m_texture = -1;
	spriteDesc.m_rect[1] = sVec2(0.25f, c_unk0x5326b8 * 0.25f);
	m_unk0x275c = g_overlayManager.FUN_004b33b0(&spriteDesc);
	m_unk0x2760 = g_overlayManager.FUN_004b33b0(&spriteDesc);
	m_unk0x275c->FUN_004b3070(6);
	m_unk0x2760->FUN_004b3070(6);
	m_unk0x276c = CbTextures()->FUN_004c0b70("Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0, -1, 1, 1);
	FUN_00464700();
}

// The per frame update of the builder screen. p_input is the input set (devices 0 - 2 are merged into one
// record). Returns 1 when the screen is done, -1 when the player went back a page, else 0.
// FUNCTION: LEGORACERS2 0x464240
int cCharacterBuilderManager::FUN_00464240(float p_time, cSecondaryControls* p_input)
{
	int result = 0;
	sInputDeviceRecord input;
	input.m_stickPressed = 0;
	input.m_stick = 0;
	input.m_pressed = 0;
	input.m_buttons = 0;
	if (p_input) {
		for (int i = 0; i <= 2; i++) {
			if (p_input->FUN_0042b200(i)) {
				input.FUN_004b9370(p_input->FUN_0042b2b0(i));
			}
		}
	}

	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor) {
		cursor->FUN_00424160(0);
	}

	FUN_00464d70(p_time);
	if (m_unk0x00 != 5) {
		cScrollingMenu* menu = &m_unk0x410;
		if (menu->FUN_00461de0(p_time)) {
			sMenuSelection selection;
			menu->FUN_00461b10(&selection);
			if (m_unk0x27ac) {
				m_unk0x27ac = 0;
				FUN_004653b0((sUnk0x4653b0Msg*) &selection);
			}

			int select = input.m_pressed & 1;
			int nav = 0;
			if (select == 0) {
				if (input.m_stick & 1) {
					nav = 1;
				}
				else if (input.m_stick & 2) {
					nav = 2;
				}
				else if (cursor && cursor->m_enabled) {
					switch (menu->FUN_00461cc0(cursor)) {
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

			int idx = -1;
			if (nav == 1) {
				if (menu->FUN_00461410()) {
					FUN_00465210(1, *(int*) &c_unk0x5326c0);
					idx = 3;
				}
			}
			else if (nav == 2) {
				if (menu->FUN_004615a0()) {
					FUN_00465210(2, *(int*) &c_unk0x5326c0);
					idx = 3;
				}
			}
			else if (select) {
				idx = FUN_00465240((sUnk0x4653b0Msg*) &selection);
			}
			else if (input.m_pressed & 0x202) {
				idx = 2;
				if (selection.m_row != 0) {
					menu->FUN_00461740();
					FUN_00465210(3, *(int*) &c_unk0x5326c4);
					m_unk0x00--;
					g_unk0x554490->FUN_0045faf0(0, idx, -1.0f, m_unk0x04);
				}
				else {
					result = -1;
				}
			}

			if (idx != -1) {
				cSoundVoice* sound = g_unk0x554470->m_unk0x154[idx];
				if (sound) {
					sound->VTable0x34();
				}
			}
		}
	}
	else {
		m_unk0x27b0 = p_time + m_unk0x27b0;
		if (m_unk0x27b0 > 5.0f || (input.m_pressed & 1)) {
			result = 1;
			sGfPlayer* player = GfPlayer(m_unk0x04);
			sGfColor* choice = (sGfColor*) &m_unk0x2798;
			player->m_color = *choice;
			*(int*) &player->m_unk0x334[0] = m_unk0x27a8;
			int who = m_unk0x04;
			*((sGfColor*) ((char*) gpGameData + 0x7f6c) + who) = *choice;
			*(int*) ((char*) gpGameData + m_unk0x04 * 4 + 0x7f8c) = who + 8;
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
void cCharacterBuilderManager::FUN_004644d0(int p_player)
{
	m_unk0x00 = 0;
	m_unk0x04 = p_player;
	g_unk0x554490->FUN_0045faf0(0, 2, -1.0f, p_player);
	m_unk0x0c.FUN_004608a0();
	FUN_00464c20();
	FUN_00464aa0();
	FUN_004648c0();
	m_unk0x410.FUN_00460e20(m_unk0x276c, 0);
	m_unk0x275c->FUN_004b2e20(1);
	m_unk0x274c = 0;
	sMenuSelection selection;
	m_unk0x410.FUN_00461b10(&selection);
	m_unk0x2764 = selection.m_unk0x0c;
	m_unk0x2768 = -1;
	m_unk0x275c->FUN_004b3030(selection.m_unk0x0c);
	FUN_00464d70(0);
	m_unk0x2774->FUN_004b3b10(0x396, 10, 0);
	m_unk0x2778->FUN_004b3b10(0x396, 10, 0);
	m_unk0x277c->FUN_004b3b10(0x397, 10, 0);
	m_unk0x2780->FUN_004b3b10(0x397, 10, 0);
	float w = m_unk0x2774->m_width;
	float w2 = m_unk0x277c->m_width;
	float x = w * 0.5f + (k_unk0x532730 - w2);
	if (x > g_unk0x570d80) {
		x = g_unk0x570d80;
	}
	float minX = w + k_unk0x532734;
	if (x < minX) {
		x = minX;
	}
	sVec2 pos;
	pos.m_x = x;
	float y = k_unk0x532728;
	pos.m_y = y;
	m_unk0x2774->FUN_004b3d40(&pos, -1);
	pos.m_x = k_unk0x532738 + x;
	pos.m_y = k_unk0x532738 + k_unk0x532728;
	m_unk0x2778->FUN_004b3d40(&pos, -1);
	float x2 = k_unk0x532730;
	pos.m_x = x2;
	float y2 = k_unk0x53272c;
	pos.m_y = y2;
	m_unk0x277c->FUN_004b3d40(&pos, -1);
	pos.m_x = k_unk0x532738 + k_unk0x532730;
	pos.m_y = k_unk0x53272c + k_unk0x532738;
	m_unk0x2780->FUN_004b3d40(&pos, -1);
	m_unk0x2784->FUN_004b3980((const wchar_t*) ((char*) gpGameData + m_unk0x04 * 0x14 + 4), 9, 0);
	m_unk0x27ac = 1;
}

// GLOBAL: LEGORACERS2 0x532740
static const float k_unk0x532740 = 0.338f;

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

// Slides the two preview sprites (the item that goes out and the one that comes in) along the
// direction m_unk0x2744 (1 / 2 left / right, 3 / 4 down / up) and clips them to the frame. When the
// time is up and a change is waiting, the next item takes over.
// FUNCTION: LEGORACERS2 0x464d70
void cCharacterBuilderManager::FUN_00464d70(float p_time)
{
	sVec2 posA;
	posA.m_x = 0.58f;
	posA.m_y = k_unk0x532758 - (c_unk0x5326b8 * 0.25f) * 0.5f;
	sVec2 posB = posA;
	if (m_unk0x274c > p_time) {
		m_unk0x274c = m_unk0x274c - p_time;
		float f = m_unk0x274c * m_unk0x2754;
		switch (m_unk0x2744) {
		case 1:
			posA.m_x = k_unk0x532750 - f * 0.245f;
			posB.m_x = (1.0f - f) * 0.245f + posB.m_x;
			break;
		case 2:
			posA.m_x = f * 0.245f + k_unk0x532750;
			posB.m_x = posB.m_x - (1.0f - f) * 0.245f;
			break;
		case 4: {
			float g = c_unk0x5326b8 * 0.25f;
			float step = ((k_unk0x53274c - g) - (k_unk0x532758 - g * 0.5f)) + g;
			posA.m_y = step * f + posA.m_y;
			posB.m_y = posB.m_y - (1.0f - f) * step;
			break;
		}
		case 3: {
			float g = c_unk0x5326b8 * 0.25f;
			float step = ((k_unk0x53274c - g) - (k_unk0x532758 - g * 0.5f)) + g;
			posA.m_y = posA.m_y - step * f;
			posB.m_y = (1.0f - f) * step + posB.m_y;
			break;
		}
		}
	}
	else {
		posB.m_x = 0.825f;
	}
	m_unk0x275c->FUN_004b2e40(&posA);
	m_unk0x2760->FUN_004b2e40(&posB);
	m_unk0x275c->FUN_004b3030(m_unk0x2764);
	m_unk0x2760->FUN_004b3030(m_unk0x2768);
	FUN_00464ff0(m_unk0x275c);
	FUN_00464ff0(m_unk0x2760);
	if (m_unk0x2758 > p_time) {
		m_unk0x2758 = m_unk0x2758 - p_time;
		if (m_unk0x2758 < p_time) {
			m_unk0x2744 = m_unk0x2748;
			m_unk0x274c = m_unk0x2750;
			m_unk0x2768 = m_unk0x2764;
			m_unk0x2754 = 1.0f / m_unk0x2750;
			sMenuSelection selection;
			m_unk0x410.FUN_00461b10(&selection);
			m_unk0x2764 = selection.m_unk0x0c;
		}
	}
}

// Fits one preview sprite into the frame: its position is clipped against the frame's edges (the
// texture coordinates follow) or the sprite is hidden when it is completely outside.
// FUNCTION: LEGORACERS2 0x464ff0
void cCharacterBuilderManager::FUN_00464ff0(cOverlay* p_sprite)
{
	float uv0[2];
	float uv1[2];
	float size[2];
	float pos[2];
	uv0[0] = 0.0f;
	uv0[1] = 1.0f;
	pos[0] = p_sprite->m_desc.m_rect[0].m_x;
	pos[1] = p_sprite->m_desc.m_rect[0].m_y;
	float height = c_unk0x5326b8 * 0.25f;
	uv1[0] = 1.0f;
	uv1[1] = 0.0f;
	size[0] = 0.25f;
	size[1] = height;
	if (pos[0] < k_unk0x532760) {
		float d = k_unk0x532760 - pos[0];
		if (d > 0.25f) {
			p_sprite->FUN_004b2e20(0);
			return;
		}
		uv0[0] = d * 4.0f;
		size[0] = (1.0f - uv0[0]) * 0.25f;
		pos[0] = pos[0] + d;
	} else if (pos[0] > k_unk0x53275c) {
		float d = pos[0] - k_unk0x53275c;
		if (d > 0.25f) {
			p_sprite->FUN_004b2e20(0);
			return;
		}
		uv1[0] = 1.0f - d * 4.0f;
		size[0] = uv1[0] * 0.25f;
	}
	if (pos[1] < k_unk0x532740) {
		float d = k_unk0x532740 - pos[1];
		if (d > height) {
			p_sprite->FUN_004b2e20(0);
			return;
		}
		uv0[1] = 1.0f - (1.0f / height) * d;
		size[1] = size[1] * uv0[1];
		pos[1] = pos[1] + d;
		p_sprite->FUN_004b2e40((sVec2*) pos);
		p_sprite->FUN_004b2f30((sVec2*) size);
		p_sprite->FUN_004b3000((sVec2*) uv0, (sVec2*) uv1, -1);
		p_sprite->FUN_004b2e20(1);
		return;
	} else {
		float limit = k_unk0x53274c - height;
		if (pos[1] > limit) {
			float d = pos[1] - limit;
			if (d > height) {
				p_sprite->FUN_004b2e20(0);
				return;
			}
			uv1[1] = (1.0f / height) * d;
			size[1] = (1.0f - uv1[1]) * size[1];
		}
	}
	p_sprite->FUN_004b2e40((sVec2*) pos);
	p_sprite->FUN_004b2f30((sVec2*) size);
	p_sprite->FUN_004b3000((sVec2*) uv0, (sVec2*) uv1, -1);
	p_sprite->FUN_004b2e20(1);
}

// FUNCTION: LEGORACERS2 0x464700
void cCharacterBuilderManager::FUN_00464700()
{
	m_unk0x00 = -1;
	cUnk0x554490* g = g_unk0x554490;
	if (!g->m_id) {
		g->FUN_00460050(0);
	}
	m_unk0x0c.FUN_004608d0();
	m_unk0x410.FUN_00460f10();
	FUN_00464a60();
	FUN_00464bb0();
	FUN_00464d30();
	m_unk0x275c->FUN_004b2e20(0);
	m_unk0x2760->FUN_004b2e20(0);
	m_unk0x2774->FUN_004b3b10(-1, 0, 0);
	m_unk0x2778->FUN_004b3b10(-1, 0, 0);
	m_unk0x277c->FUN_004b3b10(-1, 0, 0);
	m_unk0x2780->FUN_004b3b10(-1, 0, 0);
	m_unk0x2784->FUN_004b3b10(-1, 0, 0);
	m_unk0x00 = -1;
}

// FUNCTION: LEGORACERS2 0x4647c0
void cCharacterBuilderManager::FUN_004647c0()
{
	m_unk0x2784->FUN_004b3920();
	m_unk0x2780->FUN_004b3920();
	m_unk0x277c->FUN_004b3920();
	m_unk0x2778->FUN_004b3920();
	m_unk0x2774->FUN_004b3920();
	m_unk0x0c.FUN_00460900();
	m_unk0x410.FUN_004612a0();
	m_unk0x275c->FUN_004b2e00();
	m_unk0x2760->FUN_004b2e00();
	((cUnk0x549dfcB*) gpRenderer)->FUN_004c0ee0(m_unk0x276c, 1);
}

// FUNCTION: LEGORACERS2 0x464840
void cCharacterBuilderManager::FUN_00464840()
{
	m_unk0x410.FUN_00460a60();
	int i = 0;
	if (0 < g_unk0x544be8) {
		sUnk0x544b98* a = g_unk0x544b98;
		do {
			m_unk0x410.FUN_00460b10(a);
			i++;
			a++;
		} while (i < g_unk0x544be8);
	}
	i = 0;
	if (0 < g_unk0x5454f8) {
		sUnk0x544bf0* b = g_unk0x544bf0;
		do {
			m_unk0x410.FUN_00460b60(b, 1);
			i++;
			b++;
		} while (i < g_unk0x5454f8);
	}
	m_unk0x410.FUN_00461260((cFont*) m_unk0x08);
	m_unk0x410.FUN_00460cd0();
}

// FUNCTION: LEGORACERS2 0x4648c0
void cCharacterBuilderManager::FUN_004648c0()
{
	if (m_unk0x2720 == -1) {
		m_unk0x2720 = FUN_inline_Unk554470()->FUN_00429180(&m_unk0x271c);
	}
	cBodypartManager* db = g_unk0x554494;
	m_unk0x2788 = db->m_unk0x460 - 8;
	m_unk0x278c = db->m_unk0x468 - 8;
	m_unk0x2790 = db->m_unk0x458 - 8;
	m_unk0x2794 = db->m_unk0x470 - 8;
	sUnk0x53e3bcEntry* sel = (sUnk0x53e3bcEntry*) ((char*) gpGameData + 0x7f6c) + m_unk0x04;
	sUnk0x53e3bcEntry e = *sel;
	int a = e.m_unk0x00 - m_unk0x2790;
	int b = e.m_unk0x04 - m_unk0x2794;
	int c = e.m_unk0x08 - m_unk0x2788;
	int d = e.m_unk0x0c - m_unk0x278c;
	if (a < 0 || a >= 8) {
		a = 0;
	}
	if (b < 0 || b >= 8) {
		b = 0;
	}
	if (c < 0 || c >= 8) {
		c = 0;
	}
	if (d < 0 || d >= 8) {
		d = 0;
	}
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f570(m_unk0x2790 - 1);
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f690(m_unk0x2794 + b);
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f650(0);
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f5d0(m_unk0x2788 - 1, 0);
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f610(m_unk0x278c - 1);
	m_unk0x410.FUN_00461b80(0, b, 0);
	m_unk0x410.FUN_00461b80(1, a, 0);
	m_unk0x410.FUN_00461b80(2, c, 0);
	m_unk0x410.FUN_00461b80(3, d, 0);
	((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f6e0(3);
}

// FUNCTION: LEGORACERS2 0x464a60
void cCharacterBuilderManager::FUN_00464a60()
{
	if (m_unk0x2720 != -1) {
		FUN_inline_Unk554470()->FUN_004291e0(&m_unk0x271c, m_unk0x2720);
		m_unk0x271c = 0;
		m_unk0x2720 = -1;
	}
}

// FUNCTION: LEGORACERS2 0x464aa0
void cCharacterBuilderManager::FUN_00464aa0()
{
	if (m_unk0x2730 == -1) {
		m_unk0x2730 = FUN_inline_Unk554470()->FUN_00429220(&m_unk0x272c);
	}
	((cUnk0x429220*) m_unk0x272c)->m_ambient = g_unk0x570cf8;
	((cUnk0x429220*) m_unk0x272c)->FUN_004bedb0();
	sUnk0x570d88* l = g_unk0x570d88;
	int i = 0;
	for (; (int) &l->m_direction < (int) &g_unk0x570d88[2].m_direction; l++, i++) {
		if (m_unk0x273c[i] == -1) {
			m_unk0x273c[i] = FUN_inline_Unk554470()->FUN_004292a0(&m_unk0x2734[i]);
			l->m_direction.FUN_004a4c80();
			cUnk0x4292a0* light = (cUnk0x4292a0*) m_unk0x2734[i];
			light->m_params.m_diffuse = l->m_diffuse;
			light->m_params.m_specular = l->m_specular;
			light->m_params.m_ambient = l->m_ambient;
			light->m_params.m_direction = l->m_direction;
			((cUnk0x4bed30*) &light->m_params)->FUN_004bed30(1);
			light->FUN_004bef60();
		}
	}
}

// FUNCTION: LEGORACERS2 0x464bb0
void cCharacterBuilderManager::FUN_00464bb0()
{
	for (int i = 1; i >= 0; i--) {
		if (m_unk0x273c[i] != -1) {
			FUN_inline_Unk554470()->FUN_00429320(&m_unk0x2734[i], m_unk0x273c[i]);
			m_unk0x273c[i] = -1;
			m_unk0x2734[i] = 0;
		}
	}
	if (m_unk0x2730 != -1) {
		FUN_inline_Unk554470()->FUN_00429280(&m_unk0x272c, m_unk0x2730);
		m_unk0x2730 = -1;
		m_unk0x272c = 0;
	}
}

// GLOBAL: LEGORACERS2 0x53273c
static const float k_unk0x53273c = 0.055f;

// GLOBAL: LEGORACERS2 0x532744
static const float k_unk0x532744 = 0.34f;

// GLOBAL: LEGORACERS2 0x532748
static const float k_unk0x532748 = 0.634f;

// Rounds with the FPU's rounding mode (hand-written fistp, hence the ebp frames).
static inline int FUN_inline_Round(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// FUNCTION: LEGORACERS2 0x464c20
void cCharacterBuilderManager::FUN_00464c20()
{
	m_unk0x2728 = FUN_inline_Unk554470()->FUN_004290b0(&m_unk0x2724);
	sDisplayOptions* d = gpDisplayChars;
	float fw = (float) d->m_width;
	float fh;
	int h = FUN_inline_Round((fh = (float) d->m_height) * k_unk0x532748);
	int w = FUN_inline_Round(fw * k_unk0x532744);
	int y = FUN_inline_Round(fh * k_unk0x532740);
	int x = FUN_inline_Round(fw * k_unk0x53273c);
	((cUnk0x4ba810*) m_unk0x2724)->FUN_004ba810(sUnk0x4ba810Rect(x, y, w, h));
	((cUnk0x4ba810*) m_unk0x2724)->m_fov = 47.5f;
	((cUnk0x4ba810*) m_unk0x2724)->FUN_004ba3b0();
	sVec3 up = { 0.0f, 1.0f, 0.0f };
	sVec3 target = { 0.0f, 0.5f, 0.0f };
	sVec3 eye = { -0.8f, 1.3f, 2.4f };
	((cUnk0x4ba810*) m_unk0x2724)->FUN_004bb120(&eye, &target, &up);
}

// FUNCTION: LEGORACERS2 0x464d30
void cCharacterBuilderManager::FUN_00464d30()
{
	if (m_unk0x2728 != -1) {
		FUN_inline_Unk554470()->FUN_00429130(&m_unk0x2724, m_unk0x2728);
		m_unk0x2724 = 0;
		m_unk0x2728 = -1;
	}
}

// GLOBAL: LEGORACERS2 0x532724
static const float k_unk0x532724 = 0.1f;

// FUNCTION: LEGORACERS2 0x465210
void cCharacterBuilderManager::FUN_00465210(int p_a, int p_b)
{
	m_unk0x2758 = k_unk0x532724;
	m_unk0x2748 = p_a;
	m_unk0x2750 = *(float*) &p_b;
	m_unk0x27ac = 1;
}

// FUNCTION: LEGORACERS2 0x4653b0
void cCharacterBuilderManager::FUN_004653b0(sUnk0x4653b0Msg* p_msg)
{
	int v;
	switch (p_msg->m_type) {
	case 0:
		v = m_unk0x2794 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f690(v);
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f650(0);
		m_unk0x279c = v;
		m_unk0x27a8 = p_msg->m_value < 5;
		return;
	case 1:
		v = m_unk0x2790 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f570(v);
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f690(m_unk0x279c);
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f650(0);
		m_unk0x2798 = v;
		return;
	case 2:
		v = m_unk0x2788 + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f5d0(v, 0);
		m_unk0x27a0 = v;
		return;
	case 3:
		v = m_unk0x278c + p_msg->m_value;
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_0044f610(v);
		m_unk0x27a4 = v;
	}
}

extern const float c_unk0x5326c4; // 0x5326c4 (0.4), defined in scrollingmenu.cpp

// FUNCTION: LEGORACERS2 0x465240
int cCharacterBuilderManager::FUN_00465240(sUnk0x4653b0Msg* p_msg)
{
	int result = 5;
	switch (p_msg->m_type) {
	case 0:
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_00450300("CB_HEAD", 1.0f, 0);
		m_unk0x410.FUN_004618d0(-1);
		FUN_00465210(4, *(int*) &c_unk0x5326c4);
		break;
	case 1:
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_00450300("CB_HAT", 1.0f, 0);
		m_unk0x410.FUN_004618d0(-1);
		FUN_00465210(4, *(int*) &c_unk0x5326c4);
		break;
	case 2:
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_00450300("CB_TORSO", 1.0f, 0);
		m_unk0x410.FUN_004618d0(-1);
		FUN_00465210(4, *(int*) &c_unk0x5326c4);
		break;
	case 3:
		((cUnk0x1f4Obj*) m_unk0x271c)->FUN_00450300("CB_LEGS", 0.66f, 0);
		m_unk0x410.FUN_004618d0(-1);
		FUN_00465210(4, *(int*) &c_unk0x5326c4);
		break;
	case 4:
		switch (p_msg->m_value) {
		case 0:
			result = 0;
			((cUnk0x1f4Obj*) m_unk0x271c)->FUN_00450300("CB_FINISHED", 1.0f, 0);
			m_unk0x27b0 = 0;
			break;
		case 1:
			result = 2;
			m_unk0x410.FUN_004618d0(-1);
			FUN_00465210(4, *(int*) &c_unk0x5326c4);
			m_unk0x410.FUN_00461b80(4, 0, 0);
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
