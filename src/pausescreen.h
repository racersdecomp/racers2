#ifndef PAUSESCREEN_H
#define PAUSESCREEN_H

#include "gameview.h"
#include "pausemode.h"
#include "ptrlist.h"
#include "objectlist.h"

// cPauseListener (the base of the objects that are told about pausing): pausemode.h.

// The data of the pause screen, a non-virtual second base of cPauseScreen (at 0x08). Evidence: the inlined
// constructor in 0x407250 stores 0x04, then these fields, and the vtable LAST (hierscan VPTR-LAST: data stored
// before the vptr lives in bases; mi1 / b70 g).
struct sPauseScreenData {
	sPauseScreenData()
	{
		m_unk0x14 = 0;
		m_unk0x10 = 0;
		m_unk0x0c = 0;
		m_unk0x08 = 0;
		m_sprite = 0;
	}

	int m_unk0x08;        // 0x08
	int m_unk0x0c;        // 0x0c
	int m_unk0x10;        // 0x10
	int m_unk0x14;        // 0x14
	sOverlaySprite* m_sprite; // 0x18
};

// The listener that shows the pause screen: a half transparent white sprite (the overlay
// layer 5) that is created when the game pauses and removed when it resumes. The name is a
// guess; there is no factory for it.
// SIZE 0x1c
// VTABLE: LEGORACERS2 0x52f5d8
class cPauseScreen : public cPauseListener, public sPauseScreenData {
public:
	// Inline in the Game Manager's init (0x407250), which owns the only instance (m_unk0x70).
	cPauseScreen() {}

	virtual void VTable0x00();         // 0x40b670
	virtual void VTable0x04();         // 0x40b680
	virtual void VTable0x08(int p_a);  // 0x40b6f0
	virtual void VTable0x0c();         // 0x40b850
	virtual void VTable0x10(float p_dt); // 0x40b6a0
};

// The "Pause Detector" object (its string is at 0x407367, in the previous unit): a cObject that
// decides every frame whether the game should pause itself. Its vtable is 0x52f5ec and only
// overrides slot 6. The rest of the class is in the previous unit; only this method is here.
// VTABLE: LEGORACERS2 0x52f5ec
class cPauseDetector : public cObject {
public:
	virtual int VTable0x18(float p_dt); // 0x40b4e0
};

#endif // PAUSESCREEN_H
