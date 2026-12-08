#ifndef CARBUILDERSCREEN_H
#define CARBUILDERSCREEN_H

#include "model.h"
#include "carbuilderentry.h"
#include "objectlist.h"
#include "overlay.h"
#include "uniquebricks.h"
#include "gmglobals.h"

class cLegoMiniFig; // minifig.h
#include "hudwidget.h"
#include "voiceplayer.h"
#include "scrollingmenu.h"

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
	static void FUN_inline_Clear(sCarBuilderIds* p_ids)
	{
		for (int i = 0; i < 5; i++) {
			p_ids->m_ids[i] = -1;
		}
	}

	int m_ids[5];
};

// 0x44 bytes: the description of one menu item, filled in by the small helpers 0x469450 ...
// SIZE 0x44
struct sBrickCreationWrapper; // PS2 name; layout not recovered

struct sCarBuilderItemDesc {
	int m_type;      // 0x00
	int m_unk0x04;   // 0x04
	int m_id;        // 0x08
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
	int m_unk0x14;   // 0x14
	int m_unk0x18;   // 0x18
	int m_unk0x1c;   // 0x1c
	int m_unk0x20;   // 0x20
	int m_unk0x24;   // 0x24
	int m_unk0x28;   // 0x28
	int m_unk0x2c;   // 0x2c
	sCarBuilderIds m_unk0x30; // 0x30
};

// Sub-objects of the screen: the icon set (m_menuA) and the scrolling menu (m_menuB) of
// scrollingmenu.h. The resource tracker g_unk0x554470 is cHudResources (hudwidget.h), the object
// g_unk0x554490 cNPCTextManager (voiceplayer.h): Game Manager members (gmglobals.h).

// The object at cCarBuilderManager::m_unk0x24 (hudwidget.h cHudView).
typedef cHudView cCarBuilderSub24;

// The object at cCarBuilderObject::m_unk0x1a0. Provisional.
class cCarBuilderPart {
public:
	int FindSeatPosition(int p_a, int p_b, Vector* p_out, int p_flag);
};

// The object at cCarBuilderManager::m_object (a cObject; the class is not known). Provisional.
class cCarBuilderObject : public cObject {
public:
	void ClearBrickManager();
	void DeselectCurrentBrick();

	int GetCurrentChassisSeatPos(Vector* p_out, int p_flag);

	char m_unk0x58[0x10];          // 0x58
	int m_unk0x68;                 // 0x68
	char m_unk0x6c[0x1a0 - 0x6c];  // 0x6c
	cCarBuilderPart* m_unk0x1a0;   // 0x1a0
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
	int GetStoredWheelModel(int p_index);
	void LoadPreBuiltCars();
	void DestroyPreBuiltCars();
	void FUN_00467f80(int p_slot);
	void End();
	void Destroy();
	void ReturnMiniFig();
	void ReturnLights();
	void ReturnCameras();
	void GetDriverPos(Vector* p_out);
	// Helpers that fill a menu item description (members: the callers load ecx = this; they do not use it).
	void MakeTickMenuItem(int p_a, sCarBuilderItemDesc* p_desc);
	// PS2: MakePreBuiltCarMenuItem(int,int,sBrickCreationWrapper*,sInitScrollingMenuItem&) and
	// MakeGarageCarMenuItem(int,sBrickCreationWrapper*,sInitScrollingMenuItem&) (global, Car Builder.cpp).
	void MakePreBuiltCarMenuItem(int p_index, int p_car, sBrickCreationWrapper* p_bricks, sCarBuilderItemDesc& p_desc);
	void MakeGarageCarMenuItem(int p_index, sBrickCreationWrapper* p_bricks, sCarBuilderItemDesc& p_desc);
	void MakeBrickMenuItem(cLegoUniqueBlocks* p_bricks, const char* p_name, int p_flag, int p_id, sCarBuilderItemDesc* p_desc);
	void GoBackToScrollingMenu();
	void DisableMenuItems();
	void SetBricksLeftText();
	int GetState(int* p_out);
	int GetChooseBrickState();
	int GetChassisIndexFromChassisName(const char* p_name);

	int m_unk0x00;                      // 0x00
	int m_player;                       // 0x04 index into the per-player data
	int m_state;                        // 0x08
	int m_unk0x0c;                      // 0x0c
	int m_unk0x10;                      // 0x10
	int m_unk0x14;                      // 0x14
	float m_unk0x18;                    // 0x18 timer
	cFont* m_font;                      // 0x1c
	cCarBuilderObject* m_object;        // 0x20
	cCarBuilderSub24* m_unk0x24;        // 0x24
	int m_countA;                       // 0x28
	int m_countB;                       // 0x2c
	int m_selected;                     // 0x30
	void* m_list[16];                   // 0x34
	cTextString* m_texts[4];           // 0x74 the four positioned labels
	cTextString* m_counters[2];        // 0x84 the two counters (freed and cleared by their own loops)
	cStaticOverlayManager m_menuA;                   // 0x8c
	cScrollingMenu m_menuB;             // 0x490
	int m_unk0x279c;                    // 0x279c
	int m_handles2[2];                  // 0x27a0
	void* m_ptrs2[2];                   // 0x27a8
	float m_unk0x27b0;                  // 0x27b0 angle
	float m_unk0x27b4;                  // 0x27b4 speed
	void* m_unk0x27b8;                  // 0x27b8
	int m_unk0x27bc;                    // 0x27bc
	void* m_ptrs3[3];                   // 0x27c0
	int m_handles3[3];                  // 0x27cc
	cLegoMiniFig* m_unk0x27d8;          // 0x27d8
	int m_unk0x27dc;                    // 0x27dc
	cModel** m_wheelModels;             // 0x27e0
};

int FUN_004059a0(const char* p_a, const char* p_b);

#endif // CARBUILDERSCREEN_H
