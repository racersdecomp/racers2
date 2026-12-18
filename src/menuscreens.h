#ifndef MENUSCREENS_H
#define MENUSCREENS_H

#include "menuitems.h"

struct cFont;
struct cOverlay;
class cTextString;

// Menu widget classes of units 0x425820 and 0x426410 (g22). They derive from the menu item base
// class (vtable 0x530200, constructor 0x4196f0) that worker g21 decompiles in menuitems.h; the
// minimal copy below only has what these units need. The integrator should replace it with
// g21's cMenuItem (same layout, same virtual slots) and delete src/menuitem_base_stub.cpp.

// cMenuItem, sPoint, sTextStringProps, sEdgeControlData: menuitems.h / mousecursor.h / inputstate.h.
// The table at settings +4 (0x53e3bc) is sGameData::m_playerName (gamemanager.h).

// Two arrow texts and a number text per side (six overlay texts).
// SIZE 0x60
// VTABLE: LEGORACERS2 0x530498
class cPostRaceInfo : public cMenuItem {
public:
	cPostRaceInfo();

	void Begin(int p_id, const sPoint& p_pos);

	virtual void FindMenuItemBounds();                                   // 0x4266d0: bounds
	virtual void Initialise(cFont* p_font); // slot 1: out of line (PS2)
	virtual void ShutDown(); // slot 2: out of line empty (PS2)
	virtual void End();                                   // 0x426660: shut down
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int Update(int& p_changed, const sEdgeControlData& p_input) { return 0; } // 0x4038f0
	virtual void SetClipWindow(const sPoint& p_min, const sPoint& p_max); // 0x426690

	cTextString* m_Texts[6]; // 0x48
};

// The object at 0x5544a8 (cMenuManager, GetMaxTrackNameWidth): gameview.h / gamemanager.h.

// PS2 type name (Begin's third parameter); enumerator names from what each layout shows. UNSURE-NAME.
enum eLobbyDetailsMode {
	eLobbyDetailsRace = 0,      // player names, track, race type and world sprite
	eLobbyDetailsChatEntry = 1, // the chat line being typed
	eLobbyDetailsChatLog = 2    // the last ten chat lines
};

// A menu line of twelve texts and a sprite; m_state (eLobbyDetailsMode) picks the layout.
// SIZE 0x88
// VTABLE: LEGORACERS2 0x530460
class cLobbyDetailsDisplay : public cMenuItem {
public:
	cLobbyDetailsDisplay();

	void Begin(int p_id, const sPoint& p_pos, eLobbyDetailsMode p_state); // init
	void FindRaceDetailsTabBounds(sPoint& p_min, sPoint& p_max);                // bounds of the texts

	virtual void FindMenuItemBounds();                                   // 0x426330: bounds
	virtual void Initialise(cFont* p_font); // slot 1: out of line (PS2)
	virtual void ShutDown(); // slot 2: out of line empty (PS2)
	virtual void End();                                   // 0x425d70: shut down
	virtual int Update(int& p_changed, const sEdgeControlData& p_input); // 0x425dc0

	int m_State;               // 0x48
	sPoint m_Pos;             // 0x4c
	cTextString* m_Texts[12]; // 0x54
	cOverlay* m_pSprite;  // 0x84
};

#endif // MENUSCREENS_H
