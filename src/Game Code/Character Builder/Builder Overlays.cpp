// Unit 0x463b20 - 0x463b40: a unit with no code of its own between Builder Common.cpp and Character Builder Menu Test.cpp.
// All it has is what every includer of maths.h gets: the pi constant in .rdata (0x5326fc), the 2 pi copy in .bss
// (0x570ce4) and its dynamic initialiser 0x463b20 / 0x463b30 (compiler-generated, not annotated).

#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"
#include "Game Code/Character Builder/Builder Common.h"

// The data tables of the character builder and the scrolling menu (original 0x543f50 - 0x5448c8): one object file
// of its own,
// Declaration order is the original's: the builder's icons, the two texture path buffers, the menu's icons.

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

// The path buffers are variables (256 bytes each), not literals: the menu's first icon points at the red one and
// the car builder screen loads the blue one. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5445f8
char g_redPegTexture[256] = "Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga";

// GLOBAL: LEGORACERS2 0x5446f8
char g_bluePegTexture[256] = "Game Data\\Frontend\\Ch Builder Bits\\blue_peg_tile.tga";

// The icons of the menu (0x5447f8, 3 entries; the count is at 0x5448c4).
// GLOBAL: LEGORACERS2 0x5447f8
sInitOverlayProps ScrollingMenuProps[3] = {
	{ "icon_background", 0.0f, 0.13f, 1.0f, 0.38f, 0.1f, 0.125f, 0xff, 0xff, 0xff, 0xff,
	  g_redPegTexture, 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 0 },
	{ "icon_background_trans0", 0.0f, 0.13f, 1.0f, 0.25f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xc0,
	  "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 1 },
	{ "string_background", 0.0f, 0.25f, 1.0f, 0.3f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Common\\Textures\\bricktile_1_black.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 5 },
};

// GLOBAL: LEGORACERS2 0x5448c4
int NumScrollingMenuProps = 3;
