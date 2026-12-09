#ifndef SCROLLINGMENU_H
#define SCROLLINGMENU_H

#include "overlay.h"
#include "profile.h" // sUnk0x4b33b0Desc, sUnk0x4b3470Desc, cRGBA
#include "model.h"
#include "stubs.h"
#include "display.h" // gpDisplayChars
#include "gmglobals.h"
#include "hudwidget.h" // cHudResources, cCarDisplay
#include "gamemanager.h" // cGameManager::FUN_00479030

// The scrolling menu of the car builder front-end (0x4604c0 - 0x463b20). A scrolling menu is a
// table of up to 64 rows; each row is a doubly linked list of items for each of five directions
// (the direction index is the one the code loops over with a mask of up to 5 bits). Items are
// allocated from one block sized by the constructor ("Memory for cScrollingMenu"). Only the
// functions of 600 bytes or less are decompiled; the larger ones are in scrollingmenu.cpp as stubs.
// All names are guesses.

// Sprite description as this unit builds it: the same fields and constructor as profile.h's
// sUnk0x4b33b0Desc, but the clip rectangle is not an array of sVec2 (no vector constructor is
// called in the original). SIZE 0x54
// A pair of floats with an empty inline default constructor (unlike sVec2, whose constructor is
// out of line): assigning a temporary copies it through the stack.
struct sMenuPairRaw {
	float m_x; // 0x00
	float m_y; // 0x04
};

struct sMenuPair : public sMenuPairRaw {
	sMenuPair(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}
};

struct sScrollSpriteDesc {
	sScrollSpriteDesc() : m_unk0x28(0xffffffff) {}

	sMenuPairRaw m_unk0x00;     // 0x00
	sMenuPairRaw m_unk0x08;     // 0x08
	sMenuPairRaw m_unk0x10[2];  // 0x10
	sMenuPairRaw m_unk0x20;     // 0x20
	unsigned int m_unk0x28;  // 0x28 colour
	cUnk0x40b840 m_unk0x2c;  // 0x2c
	sMenuPairRaw m_unk0x30[2];  // 0x30
	float m_unk0x40;         // 0x40 rotation (sOverlaySpriteDesc)
	int m_unk0x44;           // 0x44
	int m_unk0x48;           // 0x48
	int m_unk0x4c;           // 0x4c
	int m_unk0x50;           // 0x50
};

// Text description as this unit builds it (see sScrollSpriteDesc). SIZE 0x34
struct sScrollTextDesc {
	cFont* m_font;        // 0x00
	int m_unk0x04;        // 0x04 colour
	sMenuPairRaw m_pos;      // 0x08
	sMenuPairRaw m_clip0;    // 0x10
	sMenuPairRaw m_clip1;    // 0x18
	int m_unk0x20;        // 0x20 flags
	int m_unk0x24;        // 0x24
	float m_unk0x28;      // 0x28 scale
	float m_unk0x2c;      // 0x2c
	int m_unk0x30;        // 0x30
};

// Description of an item for cScrollingMenu::AddItem. SIZE 0x44
struct sItemDesc {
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

// One entry of the table that cStaticOverlayManager::Build builds sprites from.
// SIZE 0x44
struct sIconDesc {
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
	float m_unk0x34;    // 0x34 sprite rotation angle (sOverlaySpriteDesc::m_unk0x40)
	int m_unk0x38;      // 0x38
	int m_unk0x3c;      // 0x3c
	int m_unk0x40;      // 0x40
};

// Named sprites (the table at 0x5447f8). SIZE 0x404
class cStaticOverlayManager {
public:
	cStaticOverlayManager();                                       // 0x460680 (out of line)
	~cStaticOverlayManager();                                      // empty (0x479030 FOLDED)
	void Build(const sIconDesc* p_descs, int p_count); // build the sprites
	void Show();                              // show all
	void Hide();                              // hide all
	void Destroy();                              // free all
	cOverlay* FUN_00460970(const char* p_name); // find by name

	cOverlay* m_sprites[0x80]; // 0x000
	const char* m_names[0x80];       // 0x200
	int m_count;                     // 0x400
};

// A text with its width, used for the two label slots. SIZE 0x0c
class cScrollingTextString {
public:
	static const float TEXT_SCROLL_SPEED; // PS2 cScrollingTextString::TEXT_SCROLL_SPEED (0x5326d4)
	cScrollingTextString();                     // 0x463870 (out of line)
	~cScrollingTextString();                    // empty, out of line (FOLDED 0x479030)
	void Initialise();             // create the text
	void FUN_00463af0(float p_dt);   // scroll
	void ShutDown();             // free the text
	void MovePosition(const sVec2* p_pos);
	void SetFontAndSize(cFont* p_font, float p_scale);
	void SetText(int p_id, unsigned int p_flags, float p_speed);
	void RepeatString(const wchar_t* p_text, unsigned int p_flags, float p_speed);

	cTextString* m_text; // 0x00
	float m_width;        // 0x04
	float m_scale;        // 0x08
};

// One item of a row; linked in each of the five directions. SIZE 0x74
struct sMenuItem {
	sMenuItem* m_prev[5]; // 0x00
	sMenuItem* m_next[5]; // 0x14
	int m_unk0x28;        // 0x28 colour / texture
	cModel* m_model;      // 0x2c
	int m_unk0x30;        // 0x30
	int m_unk0x34;        // 0x34 kind: 0 sprite, 1 model, 2 other
	int m_unk0x38;        // 0x38
	int m_id;             // 0x3c
	int m_unk0x40;        // 0x40
	unsigned int m_mask;  // 0x44 directions in which the item is reachable
	int m_unk0x48;        // 0x48
	float m_scale;        // 0x4c
	int m_unk0x50;        // 0x50
	float m_offset[3];    // 0x54
	int m_values[5];      // 0x60
};

// The table of rows: m_table[row][column], 0x1d ints per row (0x74 bytes). Pointers are stored as
// ints. Columns, with the direction (0 - 4) added to the first of each group:
enum {
	ROW_PARENT = 0x00, // row to go back to, -1: none
	ROW_COUNT = 0x01,  // items in the direction, -1: row unused
	ROW_ACTIVE = 0x06, // items with their mask bit set
	ROW_DIR = 0x0b,    // current direction
	ROW_CUR = 0x0c,    // current item
	ROW_HEAD = 0x11,   // first item
	ROW_TAIL = 0x16,   // last item
	ROW_UNK6C = 0x1b,
	ROW_LOOP = 0x1c    // the list wraps around
};

// The object that hands out the menu's camera is the Game Manager's cHudResources (g_unk0x554470,
// hudwidget.h); the effects in m_unk0x1e60 are cCarDisplay (carbrickdisplay.h, 0x46a2e0 - 0x46a8e0).

// Hide / show an object the way the menu does.
inline void FUN_inline_HideObject(cObject* p_object)
{
	p_object->m_flags.FUN_inline_SetFlagNotify(8);
}

// Show an object again the way the menu does.
inline void FUN_inline_ShowObject(cObject* p_object)
{
	p_object->m_flags.FUN_inline_ClearFlagNotify(8);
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

// Description of a row for AddTier.
struct sRowDesc {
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
	void AddTier(sRowDesc* p_desc);            // set up a row
	void AddItem(sItemDesc* p_desc, int p_mask); // add an item
	void SetFont(cFont* p_font);
	void FindModelParams(cModel* p_model, sMenuItem* p_item); // measure a model (does not use this)
	void FindCarDisplayOffset(sMenuBox* p_box, Vector* p_out);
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
	int GetCurrentSelection(sMenuSelection* p_out);
	void SetDefaultSelection(int p_row, int p_id, int p_dir);
	void SetCurrList(int p_row, int p_dir);
	void SetItemEnabled(int p_row, int p_id, int p_set, int p_dir);
	int CheckMouseActivation(class cMouseControl* p_in);
	int FUN_00461de0(float p_dt);
	__forceinline void FUN_inline_HideUnused()  // hide everything not drawn this frame
	{
		int i;
		for (i = m_numSprites; i < 0x20; i++) {
			cOverlay* s = m_sprites[i];
			s->SetVisibility(0);
		}

		for (i = m_numObjects; i < 0x32; i++) {
			cObject* o = m_objects[i];
			if (o) {
				FUN_inline_HideObject(o);
			}
		}

		for (i = m_numUnk0x1e60; i < 8; i++) {
			cCarDisplay* e = m_unk0x1e60[i];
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
	void NewLinkedListEntry(int p_row, sMenuItem* p_item, unsigned int p_mask);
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
	void FUN_00463af0(float p_dt);

	int m_table[0x40][0x1d];          // 0x0000
	sMenuItem* m_items;               // 0x1d00 block of m_capacity items
	int m_numItems;                   // 0x1d04
	int m_capacity;                   // 0x1d08
	cOverlay* m_sprites[0x20];  // 0x1d0c
	int m_numSprites;                 // 0x1d8c
	cObject* m_objects[0x32];         // 0x1d90
	int m_numObjects;                 // 0x1e58
	int m_hasObjects;                 // 0x1e5c
	cCarDisplay* m_unk0x1e60[8];      // 0x1e60
	int m_numUnk0x1e60;               // 0x1e80
	int m_hasUnk0x1e60;               // 0x1e84
	cTextString* m_texts[8];         // 0x1e88
	int m_numTexts;                   // 0x1ea8
	cOverlay* m_arrows[2];      // 0x1eac
	int m_arrowTex0;                  // 0x1eb4
	int m_arrowTex1;                  // 0x1eb8
	int m_unk0x1ebc;                  // 0x1ebc
	cCamera* m_camera;                // 0x1ec0
	int m_unk0x1ec4;                  // 0x1ec4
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
};

#endif // SCROLLINGMENU_H
