#ifndef SCROLLINGMENU_H
#define SCROLLINGMENU_H

#include "carbrickdisplay.h"
#include "generalstatic.h"

#include "hudwidget.h" // cHudResources, cCarDisplay

struct cFont;
struct cOverlay;
class cTextString;
class cModel;

// The scrolling menu of the car builder front-end (0x4604c0 - 0x463b20). A scrolling menu is a
// table of up to 64 rows; each row is a doubly linked list of items for each of five directions
// (the direction index is the one the code loops over with a mask of up to 5 bits). Items are
// allocated from one block sized by the constructor ("Memory for cScrollingMenu"). Only the
// functions of 600 bytes or less are decompiled; the larger ones are in scrollingmenu.cpp as stubs.
// All names are guesses.

// One entry of the table that cStaticOverlayManager::Build builds sprites from.
// SIZE 0x44
struct sInitOverlayProps {
	const char* m_name; // 0x00
	float m_unk0x04;    // 0x04
	float m_unk0x08;    // 0x08
	float m_unk0x0c;    // 0x0c
	float m_unk0x10;    // 0x10
	float m_unk0x14;    // 0x14
	float m_unk0x18;    // 0x18
	unsigned char m_r;  // 0x1c
	unsigned char m_g;  // 0x1d
	unsigned char m_b;  // 0x1e
	unsigned char m_a;  // 0x1f
	const char* m_texture; // 0x20
	float m_unk0x24;    // 0x24
	float m_unk0x28;    // 0x28
	float m_unk0x2c;    // 0x2c
	float m_unk0x30;    // 0x30
	float m_unk0x34;    // 0x34 sprite rotation angle (sOverlayProps::m_unk0x40)
	int m_unk0x38;      // 0x38
	int m_unk0x3c;      // 0x3c
	int m_unk0x40;      // 0x40
};

// Named sprites (the table at 0x5447f8). SIZE 0x404
class cStaticOverlayManager {
public:
	cStaticOverlayManager();                                       // 0x460680 (out of line)
	~cStaticOverlayManager();                                      // empty (0x479030 FOLDED)
	void Build(sInitOverlayProps* p_descs, int p_count); // build the sprites
	void Show();                              // show all
	void Hide();                              // hide all
	void Destroy();                              // free all
	cOverlay* FUN_00460970(const char* p_name); // find by name // PS2? cScrollingMenu::cScrollingMenu

	cOverlay* m_sprites[0x80]; // 0x000
	const char* m_names[0x80];       // 0x200
	int m_count;                     // 0x400
	int GetOverlay(char*); // PS2 (no PC body; return type assumed)
};

// A text with its width, used for the two label slots. SIZE 0x0c
class cScrollingTextString {
public:
	static const float TEXT_SCROLL_SPEED; // PS2 cScrollingTextString::TEXT_SCROLL_SPEED (0x5326d4)
	cScrollingTextString();                     // 0x463870 (out of line)
	~cScrollingTextString();                    // empty, out of line (FOLDED 0x479030)
	void Initialise();             // create the text
	void Update(float p_dt);   // scroll
	void ShutDown();             // free the text
	void MovePosition(const sVec2* p_pos);
	void SetFontAndSize(cFont* p_font, float p_scale);
	void SetText(int p_id, int p_flags, float p_speed);
	void RepeatString(wchar_t* p_text, int p_flags, float p_speed);

	cTextString* m_text; // 0x00
	float m_width;        // 0x04
	float m_scale;        // 0x08
};

// sMenuItem::m_unk0x34 / cScrollingMenu::sInitScrollingMenuItem::m_unk0x18: what the item is drawn as. UNSURE-NAME (from the draw branches)
enum eScrollingMenuItemType {
	eScrollingMenuItemType_Sprite = 0,
	eScrollingMenuItemType_Model = 1,
	eScrollingMenuItemType_CarDisplay = 2
};

// cScrollingMenu::m_state, and the queued move in m_pending. UNSURE-NAME (from what Update runs per value)
enum eScrollingMenuState {
	eScrollingMenuState_Idle = 0,
	eScrollingMenuState_MoveLeft = 1,
	eScrollingMenuState_MoveRight = 2,
	eScrollingMenuState_MoveUp = 3,
	eScrollingMenuState_MoveDown = 4,
	eScrollingMenuState_FadeText = 5
};

// One item of a row; linked in each of the five directions. SIZE 0x74
struct sMenuItem {
	// The row a move goes to: the given one, or this item's link (op63: was scrollingmenu.cpp's file-local copy). UNSURE-NAME
	int GetTargetRow(int p_row) const
	{
		int target;

		if (p_row == -1) {
			target = m_unk0x40;
		}
		else {
			target = p_row;
		}

		return target;
	}
	sMenuItem* m_prev[5]; // 0x00
	sMenuItem* m_next[5]; // 0x14
	int m_unk0x28;        // 0x28 colour / texture
	cModel* m_model;      // 0x2c
	int m_unk0x30;        // 0x30
	int m_unk0x34;        // 0x34 eScrollingMenuItemType
	int m_unk0x38;        // 0x38
	int m_id;             // 0x3c
	int m_unk0x40;        // 0x40
	unsigned int m_mask;  // 0x44 directions in which the item is reachable
	int m_unk0x48;        // 0x48
	float m_scale;        // 0x4c
	int m_unk0x50;        // 0x50
	Vector m_offset;      // 0x54
	int m_values[5];      // 0x60
};

// One row ("tier") of the menu: the items in each of the five directions. SIZE 0x74
// op94: real row struct (op78 layout); name follows the PS2 AddTier(sInitScrollingMenuTier&) /
// FindTierItemWithId vocabulary. UNSURE-NAME (struct and field names; PS2 debug info does not cover the menu)
struct sScrollingMenuTier {
	int m_parent;          // 0x00 row to go back to, -1: none
	int m_count[5];        // 0x04 items in the direction, -1: row unused
	int m_active[5];       // 0x18 items with their mask bit set
	int m_dir;             // 0x2c current direction
	sMenuItem* m_cur[5];   // 0x30 current item
	sMenuItem* m_head[5];  // 0x44 first item
	sMenuItem* m_tail[5];  // 0x58 last item
	int m_unk0x6c;         // 0x6c
	int m_loop;            // 0x70 the list wraps around
};

// The object that hands out the menu's camera is the Game Manager's cHudResources (gTheGameManager.m_pSecondaryManager,
// hudwidget.h); the effects in m_unk0x1e60 are cCarDisplay (carbrickdisplay.h, 0x46a2e0 - 0x46a8e0).

// Hide / show an object the way the menu does.
inline void FUN_inline_HideObject(cObject* p_object)
{
	p_object->GetControl().SetRenderSleep(1);
}

// Show an object again the way the menu does.
inline void FUN_inline_ShowObject(cObject* p_object)
{
	p_object->GetControl().SetRenderSleep(0);
}


// What cScrollingMenu::GetCurrentSelection reports about the current item. SIZE 0x1c
struct sMenuSelection {
	int m_row;     // 0x00
	int m_unk0x04; // 0x04 item link (0x40)
	int m_id;      // 0x08
	int m_unk0x0c; // 0x0c item colour / texture (0x28)
	int m_unk0x10; // 0x10 item model (0x2c)
	int m_unk0x14; // 0x14 (0x30)
	float m_scale; // 0x18
};

// Description of a row for AddTier (PS2 sInitScrollingMenuTier, MEDIUM 0x460b10).
struct sInitScrollingMenuTier {
	int m_row;      // 0x00
	int m_parent;   // 0x04
	int m_unk0x6c;  // 0x08
	int m_loop;     // 0x0c
};

// Corners of a box: the centre is half their sum, with y negated.
struct sMenuBox {
	char m_unk0x00[0xc]; // 0x00
	Vector m_a;           // 0x0c
	Vector m_b;           // 0x18
};


// SIZE 0x230c at least
class cScrollingMenu {
public:
	// Description of an item for AddItem (PS2 cScrollingMenu::sInitScrollingMenuItem, HIGH 0x460b60). SIZE 0x44
	struct sInitScrollingMenuItem {
		int m_row;              // 0x00
		int m_link;             // 0x04 row the item leads to
		int m_id;               // 0x08
		const char* m_texture;  // 0x0c
		const char* m_model;    // 0x10
		int m_unk0x14;          // 0x14
		int m_unk0x18;          // 0x18
		int m_unk0x1c;          // 0x1c
		int m_unk0x20;          // 0x20
		float m_size;           // 0x24
		int m_unk0x28;          // 0x28
		float m_offsetY;        // 0x2c
		int m_values[5];        // 0x30
	};

	static const float ENLARGED_ICON_SIZE; // PS2 cScrollingMenu::ENLARGED_ICON_SIZE (0x5326a8)
	static const float ICON_Y_POSITION; // PS2 cScrollingMenu::ICON_Y_POSITION (0x5326bc)
	static const float LEFT_RIGHT_TIME; // PS2 cScrollingMenu::LEFT_RIGHT_TIME (0x5326c0)
	static const float UP_DOWN_TIME; // PS2 cScrollingMenu::UP_DOWN_TIME (0x5326c4)
	static const float FADE_TEXT_TIME; // PS2 cScrollingMenu::FADE_TEXT_TIME (0x5326c8)
	static const float TEXT_Y_POSITION; // PS2 cScrollingMenu::TEXT_Y_POSITION (0x5326cc)
	static const float TEXT_SCALE; // PS2 cScrollingMenu::TEXT_SCALE (0x5326d0)
	static const char* DISABLED_ICON_NAME; // PS2 cScrollingMenu::DISABLED_ICON_NAME (0x543e48)
	static const char* ARROW_INACTIVE_NAME; // PS2 cScrollingMenu::ARROW_INACTIVE_NAME (0x543e4c)
	static const char* ARROW_ACTIVE_NAME; // PS2 cScrollingMenu::ARROW_ACTIVE_NAME (0x543e50)
	static const sVec2 ARROW_SIZE; // PS2 cScrollingMenu::ARROW_SIZE (0x570c60)
	static const float ICON_SIZE; // PS2 cScrollingMenu::ICON_SIZE (0x5326a4)
	static const float SCALE_AREA_X; // PS2 cScrollingMenu::SCALE_AREA_X (0x5326ac)
	static const float ICON_SPACING; // PS2 cScrollingMenu::ICON_SPACING (0x5326b0)
	static const float ICON_SPACING_Y; // PS2 cScrollingMenu::ICON_SPACING_Y (0x5326b4)
	static const float ASPECT_RATIO; // PS2 cScrollingMenu::ASPECT_RATIO (0x5326b8)
	static float INV_GROW_SIZE; // PS2 cScrollingMenu::INV_GROW_SIZE (0x570cc0)
	static float INV_SCALE_AREA_X; // PS2 cScrollingMenu::INV_SCALE_AREA_X (0x570c7c)
	cScrollingMenu(int p_capacity);                 // 0x4609e0
	~cScrollingMenu();                              // 0x460a50 (destroys m_icons)
	void BeginBuild();                            // allocate
	void AddTier(sInitScrollingMenuTier& p_desc);            // set up a row
	void AddItem(sInitScrollingMenuItem& p_desc, int p_mask); // add an item
	void SetFont(cFont* p_font);
	void FindModelParams(cModel* p_model, sMenuItem* p_item); // measure a model (does not use this)
	void FindCarDisplayOffset(sMenuBox* p_box, Vector& p_out);
	void CalculateRotationQuat(Quaternion& p_out, int p_degrees);
	void EndBuild();
	void Show(int p_a, int p_b);
	void Hide();
	void SetUpCamera();
	void ReturnCamera();                            // release the camera
	void ShowText();
	void HideText();
	void HideIcons();
	void Destroy();
	int MoveLeft();
	int MoveRight();
	void MoveUp();
	void MoveDown(int p_a);
	void MakeSureCurrentItemIsEnabled();
	int GetCurrentSelection(sMenuSelection& p_out);
	void SetDefaultSelection(int p_row, int p_id, int p_dir);
	void SetCurrList(int p_row, int p_dir);
	void SetItemEnabled(int p_row, int p_id, int p_set, int p_dir);
	int CheckMouseActivation(class cMouseControl* p_in);
	int Update(float p_dt);
	inline void FUN_inline_HideUnused()  // hide everything not drawn this frame
	{
		int i;
		for (i = m_numSprites; i < 0x20; i++) {
			cOverlay* s = m_sprites[i];
			s->SetVisibility(0);
		}

		for (i = m_numObjects; i < 0x32; i++) {
			cGeneralStatic* o = m_objects[i];
			if (o) {
				FUN_inline_HideObject(o);
			}
		}

		for (i = m_numUnk0x1e60; i < 8; i++) {
			cCarDisplay* e = m_tierIconPositions[i];
			if (e) {
				e->DestroyCar();
			}
		}

		for (i = m_numTexts; i < 8; i++) {
			cTextString* t = m_texts[i];
			if (t) {
				t->Free();
				m_texts[i] = 0;
			}
		}
	}
	sMenuItem* GetNewItem();
	void NewLinkedListEntry(int p_row, sMenuItem* p_item, int p_mask);
	sMenuItem* FindTierItemWithId(int p_row, int p_id, int p_dir);
	void InitIconOverlays();
	void InitIconObjects();
	void InitIconCarDisplays();
	void SetTierIconPositions(int p_row, sMenuItem* p_item, float p_x, float p_y);
	void DoMoveLeft();
	void DoMoveRight();
	void DoMoveUp();
	void DoMoveDown();
	void DoFadeText();
	void DoTextCrossFade(float p_alpha);
	void InitArrows();
	void ShutDownArrows();

	sScrollingMenuTier m_tiers[0x40]; // 0x0000
	sMenuItem* m_items;               // 0x1d00 block of m_capacity items
	int m_numItems;                   // 0x1d04
	int m_capacity;                   // 0x1d08
	cOverlay* m_sprites[0x20];  // 0x1d0c
	int m_numSprites;                 // 0x1d8c
	cGeneralStatic* m_objects[0x32];  // 0x1d90
	int m_numObjects;                 // 0x1e58
	int m_hasObjects;                 // 0x1e5c
	cCarDisplay* m_tierIconPositions[8];      // 0x1e60
	int m_numUnk0x1e60;               // 0x1e80
	int m_hasUnk0x1e60;               // 0x1e84
	cTextString* m_texts[8];         // 0x1e88
	int m_numTexts;                   // 0x1ea8
	cOverlay* m_arrows[2];      // 0x1eac
	int m_arrowTex0;                  // 0x1eb4
	int m_arrowTex1;                  // 0x1eb8
	cModel* m_unk0x1ebc;                  // 0x1ebc
	cCamera* m_camera;                // 0x1ec0
	int m_upCamera;                  // 0x1ec4
	sMenuItem* m_current;             // 0x1ec8
	int m_row;                        // 0x1ecc
	int m_state;                      // 0x1ed0
	int m_pending;                    // 0x1ed4
	float m_time;                     // 0x1ed8
	float m_invTime;                  // 0x1edc
	float m_speed;                    // 0x1ee0
	sMenuItem* m_previous;            // 0x1ee4
	int m_previousRow;                // 0x1ee8
	cScrollingTextString* m_labels[2];           // 0x1eec
	unsigned int m_flip;              // 0x1ef4 index into m_labels is m_flip == 0
	cStaticOverlayManager m_icons;                 // 0x1ef8
	int m_unk0x22fc;                  // 0x22fc
	int m_unk0x2300;                  // 0x2300
	int m_unk0x2304;                  // 0x2304
	int m_unk0x2308;                  // 0x2308
	void ShowIcons(); // PS2 (no PC body; return type assumed)
};

#endif // SCROLLINGMENU_H
