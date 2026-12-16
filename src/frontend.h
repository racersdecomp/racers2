#ifndef FRONTEND_H
#define FRONTEND_H

#include "objectlist.h"
#include "overlay.h"
#include "gamemanager.h"
#include "menutype.h"
#include "menuitems.h"
#include "nameentry.h"
#include "vec2.h"
#include "menulist.h"     // cLeagueTracks (0x416b20)
#include "hudiconselect.h" // cMiniFigSelect (0x42c410)

// Unit 0x41c000 - 0x4239d0: the front-end menu manager (a cObject, vtable 0x5302fc, 0x2b4 bytes) = the
// Game Manager's m_unk0xb0 "Menu Manager" (gTheGameManager.m_pMenuManager, gamemanager.h). It keeps a stack of screens (each
// level a screen id and an item selection), 14 overlay texts, one overlay sprite and 18 menu pages (the
// cMenuItem widgets of menuitems.h and others). The class name is a guess.
//
// The Game Manager members it reads: gTheGameManager.m_pSecondaryManager cSecondaryManager (gameflow.h), gTheGameManager.m_pStoryManager cStoryManager,
// gTheGameManager.m_pOverlayTextureManager cOverlayTextureManager (hudgraphics.h), gTheGameManager.m_pNetControl the network layer (cNetworkControl),
// gTheGameManager.m_pDemoManager cDemoManager, gTheGameManager.m_pFontManager cLegoFontManager; the settings gpGameData (sGameData,
// manager +0x130 = 0x554528) and the game state gpRaceData (sRaceData, manager +0x80ec = 0x55c4e4).

// The two page classes of other units that are not decompiled yet (padded to the sizes the original
// passes to operator new; stubs in stubs_ui.cpp).
// The on-screen keyboard (nameentry.h), 0x1fc bytes, built by 0x4243b0.
typedef cNameEntry sPageFlag;
// Menu item 13 (0x18c bytes, built by 0x415760) is cControllerConfig (controlconfig.h).

// The front-end's two-float point is the shared sVec2 (inline empty ctor, implicit copy).
typedef sVec2 sFrontEndPoint;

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



// One level of the screen stack (the stack starts at 0x58, level 1; level 0 is unused).
// SIZE 0x14
struct sFrontEndLevel {
	eMenuType m_screen;      // 0x00 screen id (PS2 sMenuInfo MenuID)
	eMenuControllers m_item; // 0x04 PS2 ControllerID (the item that opened it)
	int m_transient; // 0x08 popped together with the level above
	int m_unk0x0c;   // 0x0c (the selected item of a level is read through Selected())
	int m_style;     // 0x10
};

// The network application layer (gTheGameManager.m_pNetControl, the Game Manager's pNetControl) is cNetworkControl
// (gamenet.h).
class cNetworkControl;
#define FE_NET gTheGameManager.m_pNetControl


// The object at 0x549fbc (controller.h cControllerSync), vtable slots 0x3c and 0x40 as the front-end
// calls them.
class sFeObj549fbc {
public:
	virtual void Initialise();
	virtual void SetDeadPlayerCallback();
	virtual void Shutdown();
	virtual void EnumerateDevices();
	virtual void GetDevices();
	virtual void GetServiceProviders();
	virtual void SelectServiceProvider();
	virtual void EnumerateSessions();
	virtual void CancelSessionEnumeration();
	virtual void GetSessions();
	virtual void CreateSession();
	virtual void ConnectToSession();
	virtual void CloseSession();
	virtual void CloseClient();
	virtual void CloseServer();
	virtual void ServerIsReady(int p_a);
	virtual int IsServerReady();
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
extern sVec2 MenuTabOffset; // offset added to the positions of the menu texts
extern sFeColour NiceRedColour; // selected item colour (menuitems.cpp g_menuSelectedColor)
extern sFeColour NiceBlueColour;

extern const float g_unk0x5302ac;

struct sLegoControllerMappings;
struct sBrickCreationWrapper;

// PS2 sInitMenuManager (cMenuManager::cMenuManager(sInitMenuManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitMenuManager : public sInitCObject {
	sInitMenuManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// Per-screen item indices for SelectMenuItem (UNSURE-NAME: no PS2 enum; named from what each item does).
enum eFirstMenuItem { eFirstMenuItem_Slot0, eFirstMenuItem_Slot1, eFirstMenuItem_Slot2, eFirstMenuItem_Slot3 };
enum eMainMenuItem { eMainMenuItem_OnePlayer, eMainMenuItem_SplitScreen, eMainMenuItem_ChooseP1OrP2, eMainMenuItem_GameOptions, eMainMenuItem_LoadSave, eMainMenuItem_QuitGame };
enum eOnePlayerItem { eOnePlayerItem_Adventure, eOnePlayerItem_Arcade, eOnePlayerItem_NoRaceType, eOnePlayerItem_TimeAttack, eOnePlayerItem_BonusGame, eOnePlayerItem_Back };
enum eMultiPlayerItem { eMultiPlayerItem_SplitScreen, eMultiPlayerItem_Network, eMultiPlayerItem_Back = 5 };
enum eBuilderItem { eBuilderItem_CharacterBuilder, eBuilderItem_ChooseWorld, eBuilderItem_Back = 5 };
enum eGameOptionsItem { eGameOptionsItem_Sound, eGameOptionsItem_Controls, eGameOptionsItem_Graphics, eGameOptionsItem_Language, eGameOptionsItem_CatchUp, eGameOptionsItem_Back };
enum eLoadSaveItem { eLoadSaveItem_Load, eLoadSaveItem_Save, eLoadSaveItem_Back = 5 };
enum eChooseMCSlotItem { eChooseMCSlotItem_Slot1, eChooseMCSlotItem_Slot2, eChooseMCSlotItem_Back = 5 };
enum eSoundItem { eSoundItem_SFXAdjust, eSoundItem_MusicAdjust, eSoundItem_SoundQuality, eSoundItem_Back = 5 };
enum eControlsItem { eControlsItem_Player1, eControlsItem_Player2, eControlsItem_Back = 5 };
enum eGraphicsItem { eGraphicsItem_Option0, eGraphicsItem_Option1, eGraphicsItem_Option2, eGraphicsItem_Option3, eGraphicsItem_Back = 5 };
enum eLanguageItem { eLanguageItem_Language };
enum eConfigureItem { eConfigureItem_ChooseButtons, eConfigureItem_Vibration, eConfigureItem_Back = 5 };
enum eChooseButtonsItem { eChooseButtonsItem_Confirm };
enum eSplitScreenItem { eSplitScreenItem_Arcade, eSplitScreenItem_League, eSplitScreenItem_Battle, eSplitScreenItem_Adventure, eSplitScreenItem_BonusGame, eSplitScreenItem_Back };
enum eNetworkItem { eNetworkItem_Host, eNetworkItem_Join, eNetworkItem_Back = 5 };
enum eHostItem { eHostItem_Arcade, eHostItem_League, eHostItem_Battle, eHostItem_Back = 5 };
enum eChooseSessionItem { eChooseSessionItem_Session0, eChooseSessionItem_Session1, eChooseSessionItem_Session2, eChooseSessionItem_Session3, eChooseSessionItem_Session4, eChooseSessionItem_Back };
enum eChooseP1OrP2Item { eChooseP1OrP2Item_Player1, eChooseP1OrP2Item_Player2, eChooseP1OrP2Item_Back = 5 };
enum eAdventureItem { eAdventureItem_NewGame, eAdventureItem_Continue, eAdventureItem_Back = 5 };
enum eLobbyItem { eLobbyItem_StartRace, eLobbyItem_Ready, eLobbyItem_Option2, eLobbyItem_Back = 5 };
enum eLeagueItem { eLeagueItem_Start, eLeagueItem_AddTrack, eLeagueItem_RemoveTrack, eLeagueItem_EditTrack, eLeagueItem_RandomTrack, eLeagueItem_Back };
enum eChooseWorldItem { eChooseWorldItem_World0, eChooseWorldItem_World1, eChooseWorldItem_World2, eChooseWorldItem_World3, eChooseWorldItem_World4, eChooseWorldItem_Back };
enum eChooseTrackItem { eChooseTrackItem_Track0, eChooseTrackItem_Track1, eChooseTrackItem_Track2, eChooseTrackItem_Track3, eChooseTrackItem_Track4, eChooseTrackItem_Back };
enum eChooseNumberOfLapsItem { eChooseNumberOfLapsItem_Confirm };
enum eChooseBonusGameItem { eChooseBonusGameItem_Game0, eChooseBonusGameItem_Game1, eChooseBonusGameItem_Back = 5 };
enum eEnterNameItem { eEnterNameItem_Confirm };
enum eChooseRacerItem { eChooseRacerItem_Confirm };
enum eChooseCarItem { eChooseCarItem_Confirm };
enum eConfirmItem { eConfirmItem_Confirm };
enum eRacePauseItem { eRacePauseItem_Resume, eRacePauseItem_Restart, eRacePauseItem_MusicAdjust, eRacePauseItem_SFXAdjust, eRacePauseItem_Save, eRacePauseItem_Quit };
enum eFoyerPauseItem { eFoyerPauseItem_Resume, eFoyerPauseItem_MusicAdjust, eFoyerPauseItem_SFXAdjust, eFoyerPauseItem_Save, eFoyerPauseItem_Quit = 5 };
enum eYesNoItem { eYesNoItem_Confirm };
enum eAdjustItem { eAdjustItem_Done };
enum ePostRaceItem { ePostRaceItem_NextRace, ePostRaceItem_Restart, ePostRaceItem_Replay, ePostRaceItem_Explore, ePostRaceItem_Quit = 5 };
enum eSparkyFoyerItem { eSparkyFoyerItem_Resume, eSparkyFoyerItem_Save, eSparkyFoyerItem_Explore };
enum eJumpPointItem { eJumpPointItem_Point0, eJumpPointItem_Point1, eJumpPointItem_Point2, eJumpPointItem_Point3 };
enum eBonusAwardItem { eBonusAwardItem_Bonus0, eBonusAwardItem_Bonus1, eBonusAwardItem_Bonus2 };

// SIZE 0x2b4
// VTABLE: LEGORACERS2 0x5302fc
class cMenuManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cMenuManager(sInitMenuManager* p_desc);
	virtual ~cMenuManager();
	void InitialiseObject();
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x41c3f0 FOLDED
	virtual int GetObjectSize() { return sizeof(cMenuManager); }

	sFrontEndLevel& Level(int p_i) { return m_stack[p_i - 1]; }

	// The selected item of level p_i. The original addresses it as ((p_i + 4) * 0x14) from this.
	int& Selected(int p_i) { return *(int*) ((char*) this + (p_i + 4) * 0x14); }

	void ModeInitialise(eMenuMode p_flag);
	void ModeShutDown(eMenuMode p_flag);
	void FixUpFonts();
	void CreateMenuItems(eMenuMode p_flag);
	void DestroyMenuItems(eMenuMode p_flag);
	void CreateUbiquitousMenuItems();
	void DestroyUbiquitousMenuItems();
	void CreateSecondaryOnlyMenuItems();
	void DestroySecondaryOnlyMenuItems();
	eMenuReturnType UpdateMenu(float p_dt, eMenuControllers p_item, sEdgeControlData* p_extra, cSecondaryControls* p_input);
	eMenuReturnType UpdateMenuFade(float p_dt);
	void UpdateMenuTab(int p_flag);
	void SetUpMenuTab(int p_a, eMenuType p_b, int p_c, const sVec2& p_pos, sVec2& p_size);
	void PushMenu(eMenuType p_screen, eMenuControllers p_item, int p_transient);
	void PopMenu(int p_flag, int p_count);
	void ClearMenuStack();
	void StartMenu(eMenuType p_screen, eMenuControllers p_item);
	void StartNewRootMenu(eMenuType p_screen);
	void RestartMenu(eMenuControllers p_flag, eMenuType p_screen);
	int CanCancelMenu();
	void FinishMenu(int p_flag);
	void CreateMenu(eMenuType p_screen, int p_selected);
	void RemoveMenu(int p_flag);
	cMenuItem* GetMenuItem(int p_screen);
	int SelectMenuItem();
	void NotifyLoadSaveHasFinished(int p_flag);
	void SaveMenuData();
	int UpdateLeftRightMenuItems(const sEdgeControlData& p_rect, int& p_hit, int& p_item);
	void UpdateDynamicMenuOptions(const sEdgeControlData& p_input);
	void SetUpNetworkSessionsMenu();
	void SetControlsActive(int p_flag);
	void SetWaitForKeyPress(int p_flag);
	void SetActivePlayers(int p_style);
	void SetNextActivePlayers(int p_style);
	void PlayMenuSound(int p_index); // calls slot 0x34 of the sound voice at 0x554470 + 0x154 + 4 * p_index
	int IsOptionValid(int p_index);
	void FindNumMenuOptions();
	int FindMenuMaxStringWidth(float* p_pos, float* p_size);
	void GetMenuBounds(sVec2& p_pos, sVec2& p_size);
	float GetMaxTrackNameWidth(int p_group, cTextString* p_text);
	int GetParentMenuType();
	int GetGrannyMenuType();
	int GetRootMenuType();
	void FindMenuBounds(); // 721 bytes, not attempted (parameters unknown)
	float FUN_00423540(float p_a, float p_b);
	void HighlightItem(int p_index, int p_selected);
	void StartYesNoSubMenu(const sVec2& p_a, int p_b, int p_c, int p_d, int p_e, int p_f);
	void SetMenuClipWindow(const sVec2& p_min, const sVec2& p_max);
	void SetTabClipWindow(const sVec2& p_min, const sVec2& p_max);
	float GetDialValue(int p_id);
	float GetSliderValue(int p_id);
	int GetOnOffValue(int p_id);
	int GetYesNoValue(int p_id);
	int GetNumberValue(int p_id);
	int GetStringValue(int p_id);
	int GetMiniFigInfo(int p_id, sCharacterInfo& p_value);
	int GetCCData(int p_id, sBrickCreationWrapper& p_out);
	int GetNameEntryString(int p_id, wchar_t*& p_out);
	int GetControllerConfigMapping(int p_id, sLegoControllerMappings& p_value);

	sFrontEndLevel m_stack[16];   // 0x58 screen stack, see Level()
	int m_depth;                  // 0x198 number of levels
	eMenuType m_screen;           // 0x19c current screen (PS2 CurrMenuType)
	eMenuType m_target;           // 0x1a0 screen being faded in, -1 none (PS2 NextMenuType)
	int m_menuHasStarted;               // 0x1a4
	eMenuFadeMode m_fadeMode;     // 0x1a8 PS2 FadeMode
	float m_timer;                // 0x1ac
	sVec2 m_menuPos;             // 0x1b0 centre of the screen's text column (x, y)
	sVec2 m_menuBoundMin;         // 0x1b8
	sVec2 m_menuBoundMax;         // 0x1c0
	sVec2 m_menuTabBoundMin;      // 0x1c8
	sVec2 m_menuTabBoundMax;      // 0x1d0
	eMenuReturnType m_menuReturnVal;   // 0x1d8 result handed back once the fade ends
	int m_menuHasTab;               // 0x1dc
	unsigned int m_menuFlags;      // 0x1e0 flags (named m_flags in w/g36; renamed: it hid cObject::m_flags)
	int m_deBounce;               // 0x1e4
	int m_menuCancellable;               // 0x1e8
	int m_menuTransparent;               // 0x1ec
	int m_greyedOutOptions[5];            // 0x1f0
	eMenuLoadSaveState m_loadSaveState; // 0x204
	int m_yesNoSubMenuActive;               // 0x208
	cYesNo* m_pYesNoSubItem;     // 0x20c
	int m_lastYesNoMenuResult;               // 0x210
	eYesNoSubMenuTasks m_yesNoSubMenuCurrTask; // 0x214
	int m_activePlayers;               // 0x218 flags (bit 0: the second player; menuitems.cpp)
	int m_nextActivePlayers;               // 0x21c
	sVec2 m_mousePosition;             // 0x220 mouse position (PS2 DWARF: an sPoint member)
	int m_mouseActiveItem;               // 0x228
	int m_numTexts;               // 0x22c number of texts that hold something
	cTextString* m_texts[14];    // 0x230
	cOverlay* m_sprite;     // 0x268
	cMenuItem* pMenuItems[18];       // 0x26c
	void GetMenuTabBounds(sVec2& p_min, sVec2& p_max); // PS2 (no PC pair: dropped or inlined on PC) (hdr28)
	int GetMenuPos(); // PS2 (no PC body; return type assumed)
};

#endif // FRONTEND_H
