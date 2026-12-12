#ifndef MENULIST_H
#define MENULIST_H

#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "menuitems.h"

// The input handed to a menu's update is the device record (inputstate.h).
typedef sEdgeControlData sMenuInput;

// The base of the front-end menus (vtable 0x530200, ctor 0x4196f0) is w/g21's cMenuItem.
typedef cMenuItem cMenuBase;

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

	virtual void FindMenuItemBounds();                                  // 0x417350: recompute the bounds
	virtual void Initialise(cFont* p_font);                     // 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void ShutDown() {}                                // 0x479030 (a ret)
	virtual void End();                                  // 0x416da0: free the texts
	virtual int Update(int& p_out, const sMenuInput& p_input);    // 0x416df0: update
	virtual void SetClipWindow(const sVec2& p_min, const sVec2& p_max); // 0x417300: clip

	void Begin(int p_a, const sVec2& p_pos, int p_b);          // create the texts
	void SetControlsActive(int p_active);
	void SetTrackStrings();                                        // refresh the rows
	void HighlightString(int p_row, int p_selected);               // row colour
	void GetMouseActiveOption(int& p_row, const cMouseControl* p_cursor);      // row under the pointer
	void SetNewPosition(const sVec2& p_pos);                      // move

	// 0x28 / 0x30: the bounds of the rows are cMenuItem::m_boundsMin / m_boundsMax.
	int m_active;                // 0x48
	int m_selected;              // 0x4c
	sPoint2 m_pos;               // 0x50
	int m_controlsActive;               // 0x58
	cTextString* m_labels[10];  // 0x5c
	cTextString* m_values[10];  // 0x84
	cTextString* m_title;       // 0xac
	float m_unk0xb0;             // 0xb0 width of a value
	float m_unk0xb4;             // 0xb4
	sPointInit m_mouse;          // 0xb8 last pointer position
	int m_hover;                 // 0xc0 row under the pointer
};

#endif // MENULIST_H
