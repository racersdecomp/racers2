#ifndef MENULIST_H
#define MENULIST_H

#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "menuitems.h"

// A float's absolute value by masking the sign bit through an unsigned copy (the menu code's shape;
// model.h's FUN_inline_Abs masks in place and compiles differently).
inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// The input handed to a menu's update is the device record (inputstate.h).
typedef sEdgeControlData sMenuInput;

// The base of the front-end menus (vtable 0x530200, ctor 0x4196f0) is w/g21's cMenuItem.
typedef cMenuItem cMenuBase;

// The text description as the front-end code builds it (the clip rectangle is plain floats built
// inline); passed to the overlay manager by cast.
struct sTextDescPod {
	sTextDescPod() : m_font(0), m_color(0xffffffff)
	{
		m_flags = 0;
		m_layer = 0;
		*(sVec2*) &m_clip[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[1] = sVec2(1.0f, 1.0f);
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
	}

	cFont* m_font;         // 0x00
	unsigned int m_color;  // 0x04
	float m_x;             // 0x08
	float m_y;             // 0x0c
	sPoint2 m_clip[2];     // 0x10
	unsigned int m_flags;  // 0x20
	int m_layer;           // 0x24
	float m_scale;         // 0x28
	float m_speed;         // 0x2c
	int m_viewport;        // 0x30
};

struct sPointInit {
	sPointInit(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}
	float m_x;
	float m_y;
};

// A vertical list of ten rows (a label and a two digit value each) with a mouse / keyboard
// selection (the settings menus). The name and the readings of the fields are guesses.
// VTABLE: LEGORACERS2 0x52fb44
// SIZE 0xc4
class cLeagueTracks : public cMenuBase {
public:
	cLeagueTracks();

	virtual void VTable0x00();                                  // 0x417350: recompute the bounds
	virtual void VTable0x04(cFont* p_font);                     // 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                // 0x479030 (a ret)
	virtual void VTable0x0c();                                  // 0x416da0: free the texts
	virtual int VTable0x10(int* p_out, sMenuInput* p_input);    // 0x416df0: update
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max); // 0x417300: clip

	void Begin(int p_a, sVec2* p_pos, int p_b);          // create the texts
	void SetControlsActive(int p_active);
	void SetTrackStrings();                                        // refresh the rows
	void HighlightString(int p_row, int p_selected);               // row colour
	void GetMouseActiveOption(int* p_row, cMouseControl* p_cursor);      // row under the pointer
	void SetNewPosition(const sVec2* p_pos);                      // move

	// 0x28 / 0x30: the bounds of the rows are cMenuItem::m_boundsMin / m_boundsMax.
	int m_active;                // 0x48
	int m_selected;              // 0x4c
	sPoint2 m_pos;               // 0x50
	int m_unk0x58;               // 0x58
	cTextString* m_labels[10];  // 0x5c
	cTextString* m_values[10];  // 0x84
	cTextString* m_title;       // 0xac
	float m_unk0xb0;             // 0xb0 width of a value
	float m_unk0xb4;             // 0xb4
	sPointInit m_mouse;          // 0xb8 last pointer position
	int m_hover;                 // 0xc0 row under the pointer
};

#endif // MENULIST_H
