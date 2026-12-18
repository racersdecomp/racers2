#ifndef SCROLLINGMENU_H
#define SCROLLINGMENU_H

#include "carbrickdisplay.h"
#include "generalstatic.h"

#include "hudwidget.h" // cSecondaryManager, cCarDisplay

struct cFont;
struct cOverlay;
class cTextString;
class cModel;

// The scrolling menu of the car and character builder front-end. It is a table of up to 64 rows
// ("tiers"); each row holds five doubly linked item lists, one per "direction" (bit n of an item's
// mask puts it in list n). Items come from one block sized by the constructor.

// One sprite of a table that cStaticOverlayManager::Build creates. UNSURE-NAME (member names)
// SIZE 0x44
struct sInitOverlayProps {
	const char* m_name;    // 0x00 looked up by GetOverlay
	float m_x;             // 0x04 UNSURE-NAME
	float m_y;             // 0x08 UNSURE-NAME
	float m_width;         // 0x0c UNSURE-NAME
	float m_height;        // 0x10 UNSURE-NAME
	float m_tileX;         // 0x14 UNSURE-NAME
	float m_tileY;         // 0x18 UNSURE-NAME
	unsigned char m_r;     // 0x1c
	unsigned char m_g;     // 0x1d
	unsigned char m_b;     // 0x1e
	unsigned char m_a;     // 0x1f
	const char* m_texture; // 0x20
	float m_u0;            // 0x24 UNSURE-NAME
	float m_v0;            // 0x28 UNSURE-NAME
	float m_u1;            // 0x2c UNSURE-NAME
	float m_v1;            // 0x30 UNSURE-NAME
	float m_angle;         // 0x34 UNSURE-NAME
	int m_transparency;    // 0x38 UNSURE-NAME (eTransparencyType)
	int m_mode;            // 0x3c UNSURE-NAME
	int m_layer;           // 0x40 UNSURE-NAME
};

// The icon tables and the two texture path buffers, all defined in unk463b20.cpp (one object file of data).
extern sInitOverlayProps CharBuilderProps[];
extern int NumCharBuilderProps;
extern char g_redPegTexture[256];
extern char g_bluePegTexture[256];
extern sInitOverlayProps ScrollingMenuProps[];
extern int NumScrollingMenuProps;

// Named sprites (the table at 0x5447f8). SIZE 0x404
class cStaticOverlayManager {
public:
	cStaticOverlayManager();
	~cStaticOverlayManager();                                      // empty
	void Build(sInitOverlayProps* p_descs, int p_count); // build the sprites
	void Show();                              // show all
	void Hide();                              // hide all
	void Destroy();                              // free all
	cOverlay* GetOverlay(const char* p_name); // PS2 name: find by name

	cOverlay* m_sprites[0x80]; // 0x000
	const char* m_names[0x80];       // 0x200
	int m_count;                     // 0x400
};

// A text with its width, used for the two label slots. SIZE 0x0c
class cScrollingTextString {
public:
	static const float TEXT_SCROLL_SPEED;
	cScrollingTextString();
	~cScrollingTextString(); // empty
	void Initialise();             // create the text
	void Update(float p_dt);   // scroll
	void ShutDown();             // free the text
	void MovePosition(const sPoint* p_pos);
	void SetFontAndSize(cFont* p_font, float p_scale);
	void SetText(int p_id, int p_flags, float p_speed);
	void RepeatString(wchar_t* p_text, int p_flags, float p_speed);

	cTextString* m_text; // 0x00
	float m_width;        // 0x04
	float m_scale;        // 0x08
};

// cScrollingMenu::sMenuItemInternal::m_type / cScrollingMenu::sInitScrollingMenuItem::m_type: what the item is drawn as. UNSURE-NAME (from the draw branches)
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

// The menu's camera comes from the Game Manager's cSecondaryManager (gTheGameManager.m_pSecondaryManager).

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
struct sScrollingMenuItem {
	int m_row;        // 0x00
	int m_link;       // 0x04 UNSURE-NAME
	int m_id;         // 0x08
	int m_texture;    // 0x0c UNSURE-NAME
	int m_unk0x10;    // 0x10 the item's model
	int m_creation;   // 0x14 UNSURE-NAME
	float m_scale;    // 0x18
};

// Description of a row for AddTier.
struct sInitScrollingMenuTier {
	int m_row;      // 0x00
	int m_parent;   // 0x04
	int m_textId;   // 0x08 UNSURE-NAME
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
	// Description of an item for AddItem. SIZE 0x44
	struct sInitScrollingMenuItem {
		int m_row;              // 0x00
		int m_link;             // 0x04 row the item leads to
		int m_id;               // 0x08
		const char* m_texture;  // 0x0c
		const char* m_model;    // 0x10
		int m_creation;         // 0x14 UNSURE-NAME
		int m_type;             // 0x18 UNSURE-NAME
		int m_textId;           // 0x1c UNSURE-NAME
		int m_chassisIndex;     // 0x20 UNSURE-NAME
		float m_size;           // 0x24
		int m_rotation;         // 0x28 degrees; UNSURE-NAME
		float m_offsetY;        // 0x2c
		int m_values[5];        // 0x30
	};

	// One item of a row; linked in each of the five directions. SIZE 0x74
	struct sMenuItemInternal {
		// The row a move goes to: the given one, or this item's link. UNSURE-NAME
		int GetTargetRow(int p_row) const
		{
			int target;

			if (p_row == -1) {
				target = m_link;
			}
			else {
				target = p_row;
			}

			return target;
		}
		sMenuItemInternal* m_prev[5]; // 0x00
		sMenuItemInternal* m_next[5]; // 0x14
		int m_texture;        // 0x28 icon texture page, -1: none; UNSURE-NAME
		cModel* m_model;      // 0x2c
		int m_creation;       // 0x30 sBrickCreationWrapper* of a car item, else 0; UNSURE-NAME
		int m_type;           // 0x34 eScrollingMenuItemType; UNSURE-NAME
		int m_textId;         // 0x38 label string, -1: use the row's; UNSURE-NAME
		int m_id;             // 0x3c
		int m_link;           // 0x40 row the item leads to, -1: none; UNSURE-NAME
		unsigned int m_mask;  // 0x44 directions in which the item is reachable
		int m_chassisIndex;   // 0x48 WheelData entry whose wheels are drawn on the model, -1: none; UNSURE-NAME
		float m_scale;        // 0x4c
		int m_rotation;       // 0x50 turn about the vertical axis, in degrees; UNSURE-NAME
		Vector m_offset;      // 0x54
		int m_values[5];      // 0x60 per direction: number drawn under the icon; an item with one >= 0 cannot be selected
	};

	// One row ("tier") of the menu: the items in each of the five directions. SIZE 0x74
	// UNSURE-NAME (struct and field names; PS2 debug info does not cover the menu). Nested like
	// sMenuItemInternal, whose pointers it holds: UNSURE (PS2 names no function taking it)
	struct sScrollingMenuTier {
		int m_parent;          // 0x00 row to go back to, -1: none
		int m_count[5];        // 0x04 items in the direction, -1: row unused
		int m_active[5];       // 0x18 items with their mask bit set
		int m_dir;             // 0x2c current direction
		sMenuItemInternal* m_cur[5];   // 0x30 current item
		sMenuItemInternal* m_head[5];  // 0x44 first item
		sMenuItemInternal* m_tail[5];  // 0x58 last item
		int m_textId;          // 0x6c label string for items without their own; UNSURE-NAME
		int m_loop;            // 0x70 the list wraps around
	};

	static const float ENLARGED_ICON_SIZE;
	static const float ICON_Y_POSITION;
	static const float LEFT_RIGHT_TIME;
	static const float UP_DOWN_TIME;
	static const float FADE_TEXT_TIME;
	static const float TEXT_Y_POSITION;
	static const float TEXT_SCALE;
	static const char* DISABLED_ICON_NAME;
	static const char* ARROW_INACTIVE_NAME;
	static const char* ARROW_ACTIVE_NAME;
	static const sPoint ARROW_SIZE;
	static const float ICON_SIZE;
	static const float SCALE_AREA_X;
	static const float ICON_SPACING;
	static const float ICON_SPACING_Y;
	static const float ASPECT_RATIO;
	static float INV_GROW_SIZE;
	static float INV_SCALE_AREA_X;
	cScrollingMenu(int p_capacity);
	~cScrollingMenu();
	void BeginBuild();                            // allocate
	void AddTier(sInitScrollingMenuTier& p_desc);            // set up a row
	void AddItem(sInitScrollingMenuItem& p_desc, int p_mask); // add an item
	void SetFont(cFont* p_font);
	void FindModelParams(cModel* p_model, sMenuItemInternal* p_item); // scale and offset from the model's bounds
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
	int GetCurrentSelection(sScrollingMenuItem& p_out);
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

		for (i = m_numCarDisplays; i < 8; i++) {
			cCarDisplay* e = m_carDisplays[i];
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
	sMenuItemInternal* GetNewItem();
	void NewLinkedListEntry(int p_row, sMenuItemInternal* p_item, int p_mask);
	sMenuItemInternal* FindTierItemWithId(int p_row, int p_id, int p_dir);
	void InitIconOverlays();
	void InitIconObjects();
	void InitIconCarDisplays();
	void SetTierIconPositions(int p_row, sMenuItemInternal* p_item, float p_x, float p_y);
	void DoMoveLeft();
	void DoMoveRight();
	void DoMoveUp();
	void DoMoveDown();
	void DoFadeText();
	void DoTextCrossFade(float p_alpha);
	void InitArrows();
	void ShutDownArrows();

	sScrollingMenuTier m_tiers[0x40]; // 0x0000
	sMenuItemInternal* m_items;               // 0x1d00 block of m_capacity items
	int m_numItems;                   // 0x1d04
	int m_capacity;                   // 0x1d08
	cOverlay* m_sprites[0x20];  // 0x1d0c
	int m_numSprites;                 // 0x1d8c
	cGeneralStatic* m_objects[0x32];  // 0x1d90
	int m_numObjects;                 // 0x1e58
	int m_hasObjects;                 // 0x1e5c
	cCarDisplay* m_carDisplays[8];    // 0x1e60 UNSURE-NAME
	int m_numCarDisplays;             // 0x1e80 used this frame; UNSURE-NAME
	int m_hasCarDisplays;             // 0x1e84 UNSURE-NAME
	cTextString* m_texts[8];         // 0x1e88
	int m_numTexts;                   // 0x1ea8
	cOverlay* m_arrows[2];      // 0x1eac
	int m_arrowTex0;                  // 0x1eb4
	int m_arrowTex1;                  // 0x1eb8
	cModel* m_iconModel;              // 0x1ebc icon objects' own model, restored before shutdown; UNSURE-NAME
	cCamera* m_camera;                // 0x1ec0
	int m_upCamera;                  // 0x1ec4
	sMenuItemInternal* m_current;             // 0x1ec8
	int m_row;                        // 0x1ecc
	int m_state;                      // 0x1ed0
	int m_pending;                    // 0x1ed4
	float m_time;                     // 0x1ed8
	float m_invTime;                  // 0x1edc
	float m_speed;                    // 0x1ee0
	sMenuItemInternal* m_previous;            // 0x1ee4
	int m_previousRow;                // 0x1ee8
	cScrollingTextString* m_labels[2];           // 0x1eec
	unsigned int m_flip;              // 0x1ef4 index into m_labels is m_flip == 0
	cStaticOverlayManager m_icons;                 // 0x1ef8
	int m_unk0x22fc;                  // 0x22fc
	int m_disabledIconTexture;        // 0x2300 UNSURE-NAME
	int m_backgroundTexture;          // 0x2304 "icon_background" page, restored by Destroy; UNSURE-NAME
	int m_iconsHidden;                // 0x2308 UNSURE-NAME
	void ShowIcons(); // PS2 (no PC body; return type assumed)
};

#endif // SCROLLINGMENU_H
