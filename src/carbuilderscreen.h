#ifndef CARBUILDERSCREEN_H
#define CARBUILDERSCREEN_H

class cCarDisplay;
class cAmbientLight;
class cDirectionalLight;

#include "uniquebricks.h"

class cLegoMiniFig; // minifig.h
#include "scrollingmenu.h"

class cModel;
struct cFont;
class cTextString;

// Car builder front-end screen (unit 0x4663c0 - 0x46a240). The class name is a guess. Its
// layout is only known where a function in this unit touches it; the rest is padding.

// A saved car (0x2f4 bytes) as kept in the per-player data: sBrickCreationWrapper (carbuilder.h).
struct sBrickCreationWrapper;

// An entry of the screen's list (provisional): an index and an array of 0x14-byte records.
struct sCarBuilderRec {
	int m_unk0x00[3];
	int m_a; // 0x0c
	int m_b; // 0x10
};

struct sCarBuilderListEntry {
	int m_index;               // 0x00
	int m_unk0x04[3];          // 0x04
	sCarBuilderRec m_recs[1];  // 0x10
};

// Five ids, all -1 when unused.
// SIZE 0x14
struct sCarBuilderIds {
	static void FUN_inline_Clear(int* p_ids)
	{
		for (int i = 0; i < 5; i++) {
			p_ids[i] = -1;
		}
	}

	int m_ids[5];
};

// The menu item description the Make*MenuItem helpers fill in is cScrollingMenu::sInitScrollingMenuItem (scrollingmenu.h).

// Sub-objects of the screen: the icon set (m_menuA) and the scrolling menu (m_menuB) of
// scrollingmenu.h. The resource tracker gTheGameManager.m_pSecondaryManager is cHudResources (hudwidget.h), the object
// gTheGameManager.m_pNPCTextManager cNPCTextManager (voiceplayer.h): Game Manager members (gamemanager.h).



class cBrickManager; // carbuilder.h (the car builder's brick grid object)

// Screen state (m_state): named from Update's per-state behaviour.
enum eCarBuilderState {
	CBS_Inactive = -1,  // not started / after End
	CBS_Intro = 0,      // intro NPC text, then the menu is shown
	CBS_Menu = 1,       // the scrolling menu is active
	CBS_PlaceBrick = 2, // a brick is being placed (m_object->Update)
	CBS_Finished = 3    // car chosen: NPC text, then Update returns 1
};

// Update's return value (UNSURE-NAME, op152): named from what Update returns them for and what
// cSecondaryManager::UpdateObject does with them (finished -> next screen / race; back -> character builder or menu).
enum eCarBuilderResult {
	CBRes_None = 0,     // still running
	CBRes_Finished = 1, // car chosen and the closing NPC text is done
	CBRes_Back = 2      // the back button (0x202) in the intro or on the top row
};

// Menu rows (sMenuSelection::m_row) the screen tests, named from the Make*MenuItem helpers and Update's behaviour;
// rows 4-8 are the other brick categories (p_flag + 3), 0 and 2 are not identified.
enum eCarBuilderRow {
	CBR_PreBuiltCar = 1, // MakePreBuiltCarMenuItem
	CBR_Chassis = 3,     // first brick category (flag 0 = chassis)
	CBR_UseCar = 9,      // id 0 takes the car being built / chosen, else keeps building
	CBR_SaveCar = 10,    // id 0 saves into the first free garage slot
	CBR_GarageCar = 11   // MakeGarageCarMenuItem
};

// UNSURE-NAME: GetState's codes, the point of the screen the NPC talks about (named from the NPC_PV_* text each shows).
enum eCarBuilderPrompt {
	CBP_Intro = 0,
	CBP_TopBar = 1,
	CBP_PreBuiltCar = 2,
	CBP_BuildStart = 3,
	CBP_Chassis = 4,
	CBP_Bricks = 5,
	CBP_PlaceBrick = 6,
	CBP_UseCar = 7,
	CBP_SaveCar = 8,
	CBP_GarageFull = 9,
	CBP_Finished = 10
};

// SIZE 0x27e4
class cCarBuilderManager {
public:
	cCarBuilderManager();
	~cCarBuilderManager();

	void Initialise(cFont* p_font, int p_a);                      // (w/g38)
	void Begin(int p_a, int p_b, int p_c);                   // STUB
	int Update(float p_time, class cSecondaryControls* p_input);     // STUB: the per frame update
	void LoadWheelModels();
	void BuildScrollingMenu();
	void SetUpCameras();
	void UpdateCameras(float p_dt);
	void SetUpMiniFig();
	void SetUpLights();
	void DestroyWheelModels();
	cModel* GetStoredWheelModel(int p_index);
	void LoadPreBuiltCars();
	void DestroyPreBuiltCars();
	void FUN_00467f80(int p_slot); // PS2? sBrickCreationWrapper::operator =
	void End();
	void Destroy();
	void ReturnMiniFig();
	void ReturnLights();
	void ReturnCameras();
	void GetDriverPos(Vector& p_out);
	// Helpers that fill a menu item description (members: the callers load ecx = this; they do not use it).
	void MakeTickMenuItem(int p_a, cScrollingMenu::sInitScrollingMenuItem& p_desc);
	void MakeDividerMenuItem(int p_a, int* p_b, cScrollingMenu::sInitScrollingMenuItem& p_desc); // PS2 MakeDividerMenuItem(int,int*,sInitScrollingMenuItem&) per the mangled name; no PC body, so the return type is assumed
	// PS2: MakePreBuiltCarMenuItem(int,int,sBrickCreationWrapper*,sInitScrollingMenuItem&) and
	// MakeGarageCarMenuItem(int,sBrickCreationWrapper*,sInitScrollingMenuItem&) (global, Car Builder.cpp).
	void MakePreBuiltCarMenuItem(int p_index, int p_car, sBrickCreationWrapper* p_bricks, cScrollingMenu::sInitScrollingMenuItem& p_desc);
	void MakeGarageCarMenuItem(int p_index, sBrickCreationWrapper* p_bricks, cScrollingMenu::sInitScrollingMenuItem& p_desc);
	void MakeBrickMenuItem(cLegoUniqueBlocks* p_bricks, char* p_name, tBrickType p_flag, int p_id, cScrollingMenu::sInitScrollingMenuItem& p_desc);
	void GoBackToScrollingMenu();
	void DisableMenuItems();
	void SetBricksLeftText();
	int GetState(int& p_out);
	int GetChooseBrickState();
	int GetChassisIndexFromChassisName(char* p_name);
	int GetChassisIndexFromChassisName(const sFileName& p_name) { return GetChassisIndexFromChassisName((char*) p_name.m_name); }

	int m_unk0x00;                      // 0x00
	int m_player;                       // 0x04 index into the per-player data
	eCarBuilderState m_state;           // 0x08
	int m_unk0x0c;                      // 0x0c
	int m_unk0x10;                      // 0x10
	int m_unk0x14;                      // 0x14
	float m_unk0x18;                    // 0x18 timer
	cFont* m_font;                      // 0x1c
	cBrickManager* m_object;            // 0x20 PS2 pBrickManager
	cCarDisplay* m_unk0x24;             // 0x24
	int m_countA;                       // 0x28
	int m_countB;                       // 0x2c
	int m_selected;                     // 0x30
	sBrickCreationWrapper* m_list[16]; // 0x34
	cTextString* m_texts[4];           // 0x74 the four positioned labels
	cTextString* m_counters[2];        // 0x84 the two counters (freed and cleared by their own loops)
	cStaticOverlayManager m_menuA;                   // 0x8c
	cScrollingMenu m_menuB;             // 0x490
	int m_unk0x279c;                    // 0x279c
	int m_handles2[2];                  // 0x27a0
	cCamera* m_ptrs2[2];                 // 0x27a8
	float m_unk0x27b0;                  // 0x27b0 angle
	float m_unk0x27b4;                  // 0x27b4 speed
	cAmbientLight* m_unk0x27b8;         // 0x27b8
	int m_unk0x27bc;                    // 0x27bc
	cDirectionalLight* m_ptrs3[3];      // 0x27c0
	int m_handles3[3];                  // 0x27cc
	cLegoMiniFig* m_unk0x27d8;          // 0x27d8
	int m_unk0x27dc;                    // 0x27dc
	cModel** m_wheelModels;             // 0x27e0
	int GetBrickRootName(char*, char*); // PS2 (no PC body; return type assumed)
	int GetCarBuilderWorldDir(int, char*); // PS2 (no PC body; return type assumed)
	void SaveCarToGarage(int); // PS2 (no PC body; return type assumed)
};


#endif // CARBUILDERSCREEN_H
