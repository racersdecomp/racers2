#ifndef SCROLLINGMENU_H
#define SCROLLINGMENU_H

#include "overlay.h"
#include "profile.h" // sUnk0x4b33b0Desc, sUnk0x4b3470Desc, sColor
#include "model.h"
#include "stubs.h"
#include "display.h" // g_unk0x65307c
#include "gmglobals.h"
#include "hudwidget.h" // cHudResources, cHudView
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
	int m_unk0x40;           // 0x40
	int m_unk0x44;           // 0x44
	int m_unk0x48;           // 0x48
	int m_unk0x4c;           // 0x4c
	int m_unk0x50;           // 0x50
};

// Text description as this unit builds it (see sScrollSpriteDesc). SIZE 0x34
struct sScrollTextDesc {
	sFont* m_font;        // 0x00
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

// Description of an item for cScrollingMenu::FUN_00460b60. SIZE 0x44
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

// One entry of the table that cIconSet::FUN_00460690 builds sprites from.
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
	int m_unk0x34;      // 0x34
	int m_unk0x38;      // 0x38
	int m_unk0x3c;      // 0x3c
	int m_unk0x40;      // 0x40
};

// Named sprites (the table at 0x5447f8). SIZE 0x404
class cIconSet {
public:
	cIconSet();                                       // 0x460680 (out of line)
	~cIconSet() { ((cGameManager*) this)->FUN_00479030(); } // the shared empty function
	void FUN_00460690(const sIconDesc* p_descs, int p_count); // build the sprites
	void FUN_004608a0();                              // show all
	void FUN_004608d0();                              // hide all
	void FUN_00460900();                              // free all
	sOverlaySprite* FUN_00460970(const char* p_name); // find by name

	sOverlaySprite* m_sprites[0x80]; // 0x000
	const char* m_names[0x80];       // 0x200
	int m_count;                     // 0x400
};

// A text with its width, used for the two label slots. SIZE 0x0c
class cMenuText {
public:
	cMenuText();                     // 0x463870 (out of line)
	void FUN_00463880();             // create the text
	void FUN_00463af0(float p_dt);   // scroll
	void FUN_00463900();             // free the text
	void FUN_00463920(const sVec2* p_pos);
	void FUN_004639a0(sFont* p_font, float p_scale);
	void FUN_004639d0(int p_id, unsigned int p_flags, float p_speed);
	void FUN_00463a60(const wchar_t* p_text, unsigned int p_flags, float p_speed);

	cOverlayText* m_text; // 0x00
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
// hudwidget.h); the effects in m_unk0x1e60 are hudwidget.h's cHudView (0x46a2e0 - 0x46a8e0).
typedef cHudView cMenuEffect;

// Hide / show an object the way the menu does.
inline void FUN_inline_HideObject(cObject* p_object)
{
	if ((p_object->m_flags & 8) != 8) {
		p_object->m_flags |= 8;

		if (!(p_object->m_flags & 8)) {
			p_object->m_flags |= 0x2000000;
		}
	}
}

// Show an object again the way the menu does.
inline void FUN_inline_ShowObject(cObject* p_object)
{
	if (p_object->m_flags & 8) {
		p_object->m_flags &= ~8;

		if (!(p_object->m_flags & 8)) {
			p_object->m_flags |= 0x2000000;
		}
	}
}

// A vector global with a constructor (the original's sVec3 has one).
struct sMenuVec3 : public sVec3 {
	sMenuVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// What cScrollingMenu::FUN_00461b10 reports about the current item. SIZE 0x1c
struct sMenuSelection {
	int m_row;     // 0x00
	int m_unk0x04; // 0x04 item link (0x40)
	int m_id;      // 0x08
	int m_unk0x0c; // 0x0c item colour / texture (0x28)
	int m_unk0x10; // 0x10 item model (0x2c)
	int m_unk0x14; // 0x14 (0x30)
	float m_scale; // 0x18
};

// Description of a row for FUN_00460b10.
struct sRowDesc {
	int m_row;      // 0x00
	int m_parent;   // 0x04
	int m_unk0x6c;  // 0x08
	int m_loop;     // 0x0c
};

// Corners of a box: the centre is half their sum, with y negated.
struct sMenuBox {
	char m_unk0x00[0xc]; // 0x00
	sVec3 m_a;           // 0x0c
	sVec3 m_b;           // 0x18
};


// SIZE 0x230c at least
class cScrollingMenu {
public:
	cScrollingMenu(int p_capacity);                 // 0x4609e0
	~cScrollingMenu();                              // 0x460a50 (destroys m_icons)
	void FUN_00460a60();                            // allocate
	void FUN_00460b10(sRowDesc* p_desc);            // set up a row
	void FUN_00460b60(sItemDesc* p_desc, int p_mask); // add an item
	void FUN_00461260(sFont* p_font);
	void FUN_00463390(cModel* p_model, sMenuItem* p_item); // measure a model (does not use this)
	void FUN_00463550(sMenuBox* p_box, sVec3* p_out);
	void FUN_004637f0(float* p_out, int p_degrees);
	void FUN_00460cd0();
	void FUN_00460e20(int p_a, int p_b);
	void FUN_00460f10();
	void FUN_00460fd0();
	void FUN_00461110();                            // release the camera
	void FUN_00461150();
	void FUN_004611c0();
	void FUN_00461230();
	void FUN_004612a0();
	int FUN_00461410();
	int FUN_004615a0();
	void FUN_00461740();
	void FUN_004618d0(int p_a);
	void FUN_00461aa0();
	int FUN_00461b10(sMenuSelection* p_out);
	void FUN_00461b80(int p_row, int p_id, int p_dir);
	void FUN_00461be0(int p_row, int p_dir);
	void FUN_00461c20(int p_row, int p_id, unsigned int p_set, int p_dir);
	char FUN_00461cc0(class cMouseCursor* p_in);
	int FUN_00461de0(float p_dt);
	__forceinline void FUN_inline_HideUnused()  // hide everything not drawn this frame
	{
		int i;
		if (m_numSprites < 0x20) {
			sOverlaySprite** s = &m_sprites[m_numSprites];
			for (i = 0x20 - m_numSprites; i != 0; i--) {
				(*s)->FUN_004b2e20(0);
				s++;
			}
		}
		i = m_numObjects;
		if (i < 0x32) {
			cObject** o = &m_objects[i];
			for (i = 0x32 - i; i != 0; i--) {
				if (*o) {
					FUN_inline_HideObject(*o);
				}
				o++;
			}
		}
		i = m_numUnk0x1e60;
		if (i < 8) {
			cMenuEffect** e = &m_unk0x1e60[i];
			for (i = 8 - i; i != 0; i--) {
				if (*e) {
					(*e)->FUN_0046a880();
				}
				e++;
			}
		}
		i = m_numTexts;
		if (i < 8) {
			cOverlayText** t = &m_texts[i];
			for (i = 8 - i; i != 0; i--) {
				if (*t) {
					(*t)->FUN_004b3920();
					*t = 0;
				}
				t++;
			}
		}
	}
	sMenuItem* FUN_004621b0();
	void FUN_004621e0(int p_row, sMenuItem* p_item, unsigned int p_mask);
	sMenuItem* FUN_00462310(int p_row, int p_id, int p_dir);
	void FUN_00462350();
	void FUN_004624c0();
	void FUN_00462680();
	void FUN_004626e0(int p_row, sMenuItem* p_item, float p_x, float p_y);
	void FUN_00463060();
	void FUN_004630c0();
	void FUN_00463120();
	void FUN_00463200();
	void FUN_004632f0();
	void FUN_00463310(float p_alpha);
	void FUN_004635c0();
	void FUN_004637a0();
	void FUN_00463af0(float p_dt);

	int m_table[0x40][0x1d];          // 0x0000
	sMenuItem* m_items;               // 0x1d00 block of m_capacity items
	int m_numItems;                   // 0x1d04
	int m_capacity;                   // 0x1d08
	sOverlaySprite* m_sprites[0x20];  // 0x1d0c
	int m_numSprites;                 // 0x1d8c
	cObject* m_objects[0x32];         // 0x1d90
	int m_numObjects;                 // 0x1e58
	int m_hasObjects;                 // 0x1e5c
	cMenuEffect* m_unk0x1e60[8];      // 0x1e60
	int m_numUnk0x1e60;               // 0x1e80
	int m_hasUnk0x1e60;               // 0x1e84
	cOverlayText* m_texts[8];         // 0x1e88
	int m_numTexts;                   // 0x1ea8
	sOverlaySprite* m_arrows[2];      // 0x1eac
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
	cMenuText* m_labels[2];           // 0x1eec
	unsigned int m_flip;              // 0x1ef4 index into m_labels is m_flip == 0
	cIconSet m_icons;                 // 0x1ef8
	int m_unk0x22fc;                  // 0x22fc
	int m_unk0x2300;                  // 0x2300
	int m_unk0x2304;                  // 0x2304
	int m_unk0x2308;                  // 0x2308
};

#endif // SCROLLINGMENU_H
