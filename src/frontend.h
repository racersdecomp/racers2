#ifndef FRONTEND_H
#define FRONTEND_H

#include "controller.h"
#include "objectlist.h"
#include "overlay.h"
#include "pausemode.h"
#include "profile.h"
#include "random.h"
#include "gmglobals.h"
#include "menutype.h"
#include "menuitems.h"
#include "nameentry.h"
#include "menuscreens.h"  // cPostRaceInfo (0x426430), cLobbyDetailsDisplay (0x4258d0)
#include "menulist.h"     // cLeagueTracks (0x416b20)
#include "hudiconselect.h" // cMiniFigSelect (0x42c410)
#include "hudmodelselect.h" // cCarSelect (0x42b690)

// Unit 0x41c000 - 0x4239d0: the front-end menu manager (a cObject, vtable 0x5302fc, 0x2b4 bytes) = the
// Game Manager's m_unk0xb0 "Menu Manager" (g_unk0x5544a8, gmglobals.h). It keeps a stack of screens (each
// level a screen id and an item selection), 14 overlay texts, one overlay sprite and 18 menu pages (the
// cMenuItem widgets of menuitems.h and others). The class name is a guess.
//
// The Game Manager members it reads: g_unk0x554470 cSecondaryManager (gameflow.h), g_unk0x554484 cStoryManager,
// g_unk0x554488 sUnk0x554488 (mousecursor.h), g_unk0x5544b0 the network layer (sFeNetState view),
// g_unk0x5544c0 cDemoManager, g_unk0x5544c4 sHudFontHolder; the settings gpGameData (sGameSettings,
// manager +0x130 = 0x554528) and the game state gpRaceData (sGameState, manager +0x80ec = 0x55c4e4).

// The two page classes of other units that are not decompiled yet (padded to the sizes the original
// passes to operator new; stubs in stubs_ui.cpp).
// The on-screen keyboard (nameentry.h), 0x1fc bytes, built by 0x4243b0.
typedef cNameEntry sPageFlag;
// 0x18c bytes, built by 0x415760
class sPageMode : public cMenuItem {
public:
	sPageMode(); // 0x415760
	void Begin(int p_a, sVec2* p_pos, int p_player, const void* p_p1, const void* p_p2, int p_b);
	void FUN_00416a80(int p_value);
	char m_unk0x48[0x148 - 0x48];
	int m_mode; // 0x148
	char m_unk0x14c[0x18c - 0x14c];
};

// The front-end's two-float point is the shared sVec2 (inline empty ctor, implicit copy).
typedef sVec2 sFrontEndPoint;

// Text description as the front-end builds it (layout of sOverlayTextDesc).
// SIZE 0x34
struct sFrontEndTextDesc {
	struct cFont* m_font;    // 0x00
	unsigned int m_color;    // 0x04
	float m_x;               // 0x08
	float m_y;               // 0x0c
	sFrontEndPoint m_clip[2]; // 0x10
	unsigned int m_flags;    // 0x20
	int m_layer;             // 0x24
	float m_scale;           // 0x28
	float m_speed;           // 0x2c
	int m_viewport;          // 0x30
};

// Sprite description as the front-end builds it (layout of sOverlaySpriteDesc, with the
// texture handle constructed by 0x40b840).
// SIZE 0x54
struct sFrontEndSpriteDesc {
	sFrontEndSpriteDesc() : m_color(0xffffffff)
	{
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_pos = sVec2(0.0f, 0.0f);
		m_size = sVec2(0.0f, 0.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sVec2 m_pos;              // 0x00
	sVec2 m_size;             // 0x08
	sFrontEndPoint m_clip[2]; // 0x10
	float m_tileW;            // 0x20
	float m_tileH;            // 0x24
	unsigned int m_color;     // 0x28
	cUnk0x40b840 m_texture;   // 0x2c
	sFrontEndPoint m_uv[2];   // 0x30
	float m_unk0x40;          // 0x40 rotation (sOverlaySpriteDesc)
	int m_unk0x44;            // 0x44
	int m_mode;               // 0x48
	int m_viewport;           // 0x4c
	int m_layer;              // 0x50
};

// Texture handle and its texture rectangle (the records of the table in the global 0x554488).
// SIZE 0x14
struct sFrontEndTexEntry {
	sFrontEndTexEntry() : m_texture(-1)
	{
		m_uv[0] = sVec2(0.0f, 0.0f);
		m_uv[1] = sVec2(1.0f, 1.0f);
	}

	int m_texture;
	sFrontEndPoint m_uv[2];
};

// The input record the manager forwards is inputstate.h sEdgeControlData (m_buttons, m_pressed
// (bit 0 accept, 0x202 back, 0x42 ...), AxesBits, EdgeAxesBits (bit 2 up, bit 3 down)); the input
// manager is cSecondaryControls; the mouse (cSecondaryManager + 0x7c) cMouseControl.

// The record used to start out zeroed (the w/g36 placeholder had a constructor storing 0 from the last field down).
inline void FUN_inline_ClearInput(sEdgeControlData* p_rect)
{
	p_rect->EdgeAxesBits = 0;
	p_rect->AxesBits = 0;
	p_rect->m_pressed = 0;
	p_rect->m_buttons = 0;
}


// Five ints (a texture entry as copied out of the table at 0x554488 + 0x147c).
struct sFeTex5 {
	int m_v[5];
};

// One level of the screen stack (the stack starts at 0x58, level 1; level 0 is unused).
// SIZE 0x14
struct sFrontEndLevel {
	eMenuType m_screen;      // 0x00 screen id (PS2 sMenuInfo MenuID)
	eMenuControllers m_item; // 0x04 PS2 ControllerID (the item that opened it)
	int m_transient; // 0x08 popped together with the level above
	int m_unk0x0c;   // 0x0c (the selected item of a level is read through Selected())
	int m_style;     // 0x10
};

// The network application layer (g_unk0x5544b0, chatbox.h sUnk0x5544b0) as the front-end reads it.
// Its methods (0x4937f0 - 0x4943b0) are not decompiled (stubs in stubs_ui.cpp).
struct sFeNetState {
	char m_unk0x00[0x58];
	int m_unk0x58;       // 0x58
	int m_unk0x5c;       // 0x5c
	int m_unk0x60;       // 0x60
	int m_unk0x64;       // 0x64
	char m_unk0x68[0x89c - 0x68];
	char m_names[5][0x8c]; // 0x89c profile names
	int m_numNames;        // 0xb58
	char m_unk0xb5c[0x2a84 - 0xb5c];
	int m_unk0x2a84;     // 0x2a84
	void StartTheRace();
	void SendPingResponse();
	int ConnectToServer(int p_a);
	int StartServer();
	void ServerStartingPreRace();
	void NeitherServerNorClient();
	void StartClient();
};
#define FE_NET ((sFeNetState*) g_unk0x5544b0)

// One player slot of the game state (terrain.h sGamePlayerSlot, stride 0x344) as the front-end reads it.
struct sFePlayerRec {
	char m_unk0x00[0x20];
	int m_unk0x20[0x2f4 / 4]; // 0x20 profile copy (0x2f4 bytes)
	int m_unk0x314[4];
	int m_unk0x324;           // 0x324 value of choice-number page
	int m_unk0x328;           // 0x328
	char m_unk0x32c[0x334 - 0x32c];
	int m_unk0x334;           // 0x334
	char m_unk0x338[0x344 - 0x338];
};
#define FE_PLAYERS(state) ((sFePlayerRec*) (state)->m_slots)

// The object at 0x549fbc (controller.h cControllerSync), vtable slots 0x3c and 0x40 as the front-end
// calls them.
class sFeObj549fbc {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(int p_a);
	virtual int VTable0x40();
};

// Colours of the unit's static initialisers (a byte-wise constructor, read as one 32 bit value).
struct sFeColour {
	unsigned int m_value;
	sFeColour(unsigned char p_0, unsigned char p_1, unsigned char p_2, unsigned char p_3)
	{
		unsigned char* b = (unsigned char*) &m_value;
		b[0] = p_0;
		b[1] = p_1;
		b[2] = p_2;
		b[3] = p_3;
	}
};
// A pair of floats with a constructor (the original initialises these dynamically).
struct sFeCtorPoint {
	float m_x;
	float m_y;
	sFeCtorPoint(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}
};
extern sFeCtorPoint MenuTabOffset; // offset added to the positions of the menu texts
extern sFeColour NiceRedColour; // selected item colour (menuitems.cpp g_menuSelectedColor)
extern sFeColour NiceBlueColour;

extern int g_unk0x53ee5c[2]; // gameflow.cpp (PS2 UnlockableCars, Secondaries.cpp)
extern int NumUnlockableCars; // gameflow.cpp, 0x53ee64
extern int DefaultNumberOfLapsPerTrack[25]; // gameflow.cpp, 0x53ee68
extern const float g_unk0x5302ac;

// SIZE 0x2b4
// VTABLE: LEGORACERS2 0x5302fc
class cMenuManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cMenuManager(sObjectDesc* p_desc);
	virtual ~cMenuManager();
	void InitialiseObject();
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x41c3f0 FOLDED
	virtual int GetObjectSize() { return sizeof(cMenuManager); }

	sFrontEndLevel& Level(int p_i) { return m_stack[p_i - 1]; }

	// The selected item of level p_i. The original addresses it as ((p_i + 4) * 0x14) from this.
	int& Selected(int p_i) { return *(int*) ((char*) this + (p_i + 4) * 0x14); }

	void ModeInitialise(int p_flag);
	void ModeShutDown(int p_flag);
	void FixUpFonts();
	void CreateMenuItems(int p_flag);
	void DestroyMenuItems(int p_flag);
	void CreateUbiquitousMenuItems();
	void DestroyUbiquitousMenuItems();
	void CreateSecondaryOnlyMenuItems();
	void DestroySecondaryOnlyMenuItems();
	unsigned int UpdateMenu(float p_dt, eMenuControllers p_item, sEdgeControlData* p_extra, cSecondaryControls* p_input);
	int UpdateMenuFade(float p_dt);
	void UpdateMenuTab(int p_flag);
	void SetUpMenuTab(int p_a, eMenuType p_b, int p_c, float* p_pos, float* p_size);
	void PushMenu(eMenuType p_screen, eMenuControllers p_item, int p_transient);
	void PopMenu(int p_flag, int p_count);
	void ClearMenuStack();
	void FUN_0041dd50(eMenuType p_screen, eMenuControllers p_item);
	void StartNewRootMenu(eMenuType p_screen);
	void RestartMenu(eMenuControllers p_flag, eMenuType p_screen);
	int CanCancelMenu();
	void FinishMenu(int p_flag);
	void CreateMenu(eMenuType p_screen, int p_selected);
	static void FUN_00420bd0();
	void RemoveMenu(int p_flag);
	cMenuItem* FUN_00420c80(int p_screen);
	int SelectMenuItem();
	void NotifyLoadSaveHasFinished(int p_flag);
	void SaveMenuData();
	int UpdateLeftRightMenuItems(sEdgeControlData* p_rect, int* p_hit, int* p_item);
	void UpdateDynamicMenuOptions(void* p_input);
	void SetUpNetworkSessionsMenu();
	void SetControlsActive(int p_flag);
	void FUN_00422fa0(int p_flag);
	void SetActivePlayers(int p_style);
	void FUN_00422ff0(int p_style);
	void PlayMenuSound(int p_index); // calls slot 0x34 of the sound voice at 0x554470 + 0x154 + 4 * p_index
	int IsOptionValid(int p_index);
	void FindNumMenuOptions();
	int FindMenuMaxStringWidth(float* p_pos, float* p_size);
	void GetMenuBounds(float* p_pos, float* p_size);
	float GetMaxTrackNameWidth(int p_group, cTextString* p_text);
	int GetParentMenuType();
	int GetGrannyMenuType();
	int GetRootMenuType();
	void FindMenuBounds(); // 721 bytes, not attempted (parameters unknown)
	float FUN_00423540(float p_a, float p_b);
	void HighlightItem(int p_index, int p_selected);
	void StartYesNoSubMenu(int p_a, int p_b, int p_c, int p_d, int p_e, int p_f);
	void SetMenuClipWindow(const sVec2* p_min, const sVec2* p_max);
	void SetTabClipWindow(const sVec2* p_min, const sVec2* p_max);
	float GetDialValue(int p_id);
	float GetSliderValue(int p_id);
	int GetOnOffValue(int p_id);
	int GetYesNoValue(int p_id);
	int GetNumberValue(int p_id);
	int GetStringValue(int p_id);
	int GetMiniFigInfo(int p_id, int p_value);
	int GetCCData(int p_id, int* p_out);
	int GetNameEntryString(int p_id, int* p_out);
	int GetControllerConfigMapping(int p_id, int p_value);

	sFrontEndLevel m_stack[16];   // 0x58 screen stack, see Level()
	int m_depth;                  // 0x198 number of levels
	eMenuType m_screen;           // 0x19c current screen (PS2 CurrMenuType)
	eMenuType m_target;           // 0x1a0 screen being faded in, -1 none (PS2 NextMenuType)
	int m_unk0x1a4;               // 0x1a4
	int m_state;                  // 0x1a8 0 idle, 1 fading out, 2 fading in
	float m_timer;                // 0x1ac
	sVec2 m_unk0x1b0;             // 0x1b0 centre of the screen's text column (x, y)
	float m_unk0x1b8;             // 0x1b8
	float m_unk0x1bc;             // 0x1bc
	float m_unk0x1c0;             // 0x1c0
	float m_unk0x1c4;             // 0x1c4
	float m_unk0x1c8;             // 0x1c8
	float m_unk0x1cc;             // 0x1cc
	float m_unk0x1d0;             // 0x1d0
	float m_unk0x1d4;             // 0x1d4
	int m_unk0x1d8;               // 0x1d8 result handed back once the fade ends
	int m_unk0x1dc;               // 0x1dc
	unsigned int m_unk0x1e0;      // 0x1e0 flags (named m_flags in w/g36; renamed: it hid cObject::m_flags)
	int m_unk0x1e4;               // 0x1e4
	int m_unk0x1e8;               // 0x1e8
	int m_unk0x1ec;               // 0x1ec
	int m_unk0x1f0[5];            // 0x1f0
	int m_unk0x204;               // 0x204
	int m_unk0x208;               // 0x208
	cYesNo* m_unk0x20c;     // 0x20c
	int m_unk0x210;               // 0x210
	int m_unk0x214;               // 0x214
	int m_unk0x218;               // 0x218 flags (bit 0: the second player; menuitems.cpp)
	int m_unk0x21c;               // 0x21c
	sVec2 m_unk0x220;             // 0x220 mouse position (PS2 DWARF: an sPoint member)
	int m_unk0x228;               // 0x228
	int m_numTexts;               // 0x22c number of texts that hold something
	cTextString* m_texts[14];    // 0x230
	cOverlay* m_sprite;     // 0x268
	cMenuItem* pMenuItems[18];       // 0x26c
};

#endif // FRONTEND_H
