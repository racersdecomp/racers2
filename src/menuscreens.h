#ifndef MENUSCREENS_H
#define MENUSCREENS_H

#include "gamemanager.h"
#include "gameview.h"
#include "menuitems.h"
#include "terrain.h"
#include "overlay.h"

// Menu widget classes of units 0x425820 and 0x426410 (g22). They derive from the menu item base
// class (vtable 0x530200, constructor 0x4196f0) that worker g21 decompiles in menuitems.h; the
// minimal copy below only has what these units need. The integrator should replace it with
// g21's cMenuItem (same layout, same virtual slots) and delete src/menuitem_base_stub.cpp.

// cMenuItem, sPoint2, sTextStringProps, sEdgeControlData: menuitems.h / mousecursor.h / inputstate.h.
// The table at settings +4 (0x53e3bc) is sGameSettings::m_controls.m_names (gamemanager.h).

// Two arrow texts and a number text per side (six overlay texts).
// SIZE 0x60
// VTABLE: LEGORACERS2 0x530498
class cPostRaceInfo : public cMenuItem {
public:
	cPostRaceInfo();

	void Begin(int p_id, const sVec2& p_pos);

	virtual void FindMenuItemBounds();                                   // 0x4266d0: bounds
	virtual void Initialise(cFont* p_font) { m_font = p_font; }  // 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void ShutDown() {}                                 // 0x479030
	virtual void End();                                   // 0x426660: shut down
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int Update(int& p_changed, const sEdgeControlData& p_input) { return 0; } // 0x4038f0
	virtual void SetClipWindow(const sVec2& p_min, const sVec2& p_max); // 0x426690

	cTextString* m_texts[6]; // 0x48
};

// The object at 0x5544a8 (cUnk0x5544a8, GetMaxTrackNameWidth): gameview.h / gmglobals.h.

// A menu line of twelve texts and a sprite; m_state 0 - 2 picks the layout.
// SIZE 0x88
// VTABLE: LEGORACERS2 0x530460
class cLobbyDetailsDisplay : public cMenuItem {
public:
	cLobbyDetailsDisplay();

	void Begin(int p_id, const sVec2& p_pos, int p_state); // init
	void FindRaceDetailsTabBounds(sVec2& p_min, sVec2& p_max);                // bounds of the texts

	virtual void FindMenuItemBounds();                                   // 0x426330: bounds
	virtual void Initialise(cFont* p_font) { m_font = p_font; }  // 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void ShutDown() {}                                 // 0x479030
	virtual void End();                                   // 0x425d70: shut down
	virtual int Update(int& p_changed, const sEdgeControlData& p_input); // 0x425dc0

	int m_state;               // 0x48
	sPoint2 m_pos;             // 0x4c
	cTextString* m_texts[12]; // 0x54
	cOverlay* m_sprite;  // 0x84
};

#endif // MENUSCREENS_H
