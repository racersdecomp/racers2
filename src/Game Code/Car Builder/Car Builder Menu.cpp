#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"
#include "Game Code/Character Builder/Builder Common.h"
#include "Game Code/Car Builder/Car Builder Menu.h"

// Unit 0x4654b0 - 0x4658c0: the row and item tables of the car builder screen's scrolling menu (used by
// Car Builder.cpp). Data only; the code is the maths.h pi initialiser pair and the dynamic initialiser
// 0x4654e0 of the item table (see BrickTypeIconFileNames).

// GLOBAL: LEGORACERS2 0x545b70
sInitScrollingMenuTier CarBuilderMenuTiers[12] = {
	{ 0, -1, 3, 0 },
	{ 1, 0, 89, 1 },
	{ 9, 0, 89, 0 },
	{ 2, 0, 90, 0 },
	{ 3, 2, 91, 1 },
	{ 4, 2, 92, 1 },
	{ 5, 2, 92, 1 },
	{ 6, 2, 92, 1 },
	{ 7, 2, 93, 1 },
	{ 8, 2, 94, 1 },
	{ 10, -1, 3, 0 },
	{ 11, 10, 534, 1 }
};

// GLOBAL: LEGORACERS2 0x545c30
int NumCarBuilderMenuTiers = 12;

// The file names of the header model and the five brick-type logos. Plain (non-const) pointers: the item
// table reads them, so everything from the first of them on is stored by the dynamic initialiser 0x4654e0
// (compiler-generated). The seventh slot is null in the image.
// GLOBAL: LEGORACERS2 0x545c34
const char* BrickTypeIconFileNames[7] = {
	"Game Data\\Frontend\\Car Builder Bits\\Meshes for headers\\car icon.MD2",
	"Game Data\\Frontend\\Car Builder Bits\\square brick logo PC.tga",
	"Game Data\\Frontend\\Car Builder Bits\\sloped brick logo PC.tga",
	"Game Data\\Frontend\\Car Builder Bits\\weird brick logo PC.tga",
	"Game Data\\Frontend\\Car Builder Bits\\windows logo PC.tga",
	"Game Data\\Frontend\\Car Builder Bits\\trim logo PC.tga",
	0
};
// GLOBAL: LEGORACERS2 0x545c50
cScrollingMenu::sInitScrollingMenuItem CarBuilderMenuItems[13] = {
	{ 0, 2, 1, "Game Data\\Frontend\\Car Builder Bits\\Chassis logo.tga", 0, 0, eScrollingMenuItemType_Sprite, 95, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 0, 0, "Game Data\\Frontend\\Car Builder Bits\\Meshes for headers\\garage.MD2", 0, eScrollingMenuItemType_Model, 96, -1, 1.4f, 225, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 9, -1, 0, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, eScrollingMenuItemType_Sprite, 87, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 9, -1, 1, "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga", 0, 0, eScrollingMenuItemType_Sprite, 88, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 0, 0, BrickTypeIconFileNames[0], 0, eScrollingMenuItemType_Model, -1, -1, 1.5f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 4, 1, BrickTypeIconFileNames[1], 0, 0, eScrollingMenuItemType_Sprite, -1, -1, 1.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 5, 2, BrickTypeIconFileNames[2], 0, 0, eScrollingMenuItemType_Sprite, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 6, 3, BrickTypeIconFileNames[3], 0, 0, eScrollingMenuItemType_Sprite, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 7, 4, BrickTypeIconFileNames[4], 0, 0, eScrollingMenuItemType_Sprite, -1, -1, 1.5f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 8, 5, BrickTypeIconFileNames[5], 0, 0, eScrollingMenuItemType_Sprite, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 9, 999, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, eScrollingMenuItemType_Sprite, 87, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 10, -1, 0, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, eScrollingMenuItemType_Sprite, 535, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 10, -1, 1, "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga", 0, 0, eScrollingMenuItemType_Sprite, 536, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } }
};

// GLOBAL: LEGORACERS2 0x545fc4
int NumCarBuilderMenuItems = 13;
