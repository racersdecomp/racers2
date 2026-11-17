#ifndef PAUSEMODE_H
#define PAUSEMODE_H

class cUnk0x679f88;

#include "modelinstance.h"

#include "objectlist.h"
#include "overlay.h"

// Unit 0x4bb640 - 0x4bb9c0: the "Global Pause Mode" object g_unk0x679f88 and the base of the
// objects that listen to it.

class cPauseListener;

// sObjectDescHeader (the 0x34-byte head of sObjectDesc): objectlist.h.

// Pause handling: the only instance is g_unk0x679f88, named "Global Pause Mode". Its vtable
// (0x5360d0) has no overrides of cObject's. Pause / unpause requests (FUN_004bb760 /
// FUN_004bb780) are applied on the next FUN_004bb850, which cObjectList's frame function calls
// once per frame. The real class name is unknown.
// SIZE 0x78
// VTABLE: LEGORACERS2 0x5360d0
class cUnk0x679f88 : public cObject {
public:
	cUnk0x679f88(const sObjectDescHeader& p_desc);

	void FUN_004bb740(cPauseListener* p_listener); // set the listener
	void FUN_004bb750(cPauseListener* p_listener); // clear the listener (argument unused)
	void FUN_004bb760(int p_a);                   // request pause
	void FUN_004bb780(int p_a);                   // request unpause
	void FUN_004bb7a0();                          // pause now
	void FUN_004bb7f0();                          // unpause now
	void FUN_004bb850();                          // per-frame update
	void FUN_004bb8f0(float p_delay);             // start a timer running out after p_delay seconds
	int FUN_004bb910();                           // timer still running
	void FUN_004bb970();                          // cancel a pause request

	float FUN_00434150(); // current time in seconds; does not use this (not in this unit)

	int m_paused;                 // 0x58
	int m_pauseRequested;         // 0x5c
	int m_unpauseRequested;       // 0x60
	int m_pauseArg;               // 0x64 passed to the listener's pause slot
	int m_unpauseArg;             // 0x68 nonzero: also resume sound
	float m_time;                 // 0x6c time of the last update
	float m_timerEnd;             // 0x70 -1 when no timer is running
	cPauseListener* m_listener;   // 0x74
};

// Base of the objects that are told about pausing (vtable 0x52f5d8 is a subclass's; no vtable
// of the base itself was kept). The name is a guess.
class cPauseListener {
public:
	cPauseListener() : m_unk0x04(0) {} // inline in cPauseScreen's constructor (0x407250)
	// match-only: unused accessors that keep the file-wide symbol counter (G10) of every unit (this header is in stubs.h)
	// where it was before the constructor existed (fscore pad scan 0-9: 6, 7, 9 keep 0x446790 mech.cpp at 100; 9 also
	// keeps 0x434ed0 at 97.08).
	int FUN_inline_Pad0() { return m_unk0x04; }
	int FUN_inline_Pad1() { return m_unk0x04; }
	int FUN_inline_Pad2() { return m_unk0x04; }
	int FUN_inline_Pad3() { return m_unk0x04; }
	int FUN_inline_Pad4() { return m_unk0x04; }
	int FUN_inline_Pad5() { return m_unk0x04; }
	int FUN_inline_Pad6() { return m_unk0x04; }
	int FUN_inline_Pad7() { return m_unk0x04; }
	int FUN_inline_Pad8() { return m_unk0x04; }

	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08(int p_a) = 0;     // paused
	virtual void VTable0x0c() = 0;            // unpaused
	virtual void VTable0x10(float p_dt) = 0;  // update while paused

	void FUN_004bb980();           // register with g_unk0x679f88
	void FUN_004bb990();           // unregister
	void FUN_004bb9a0(int p_a);
	void FUN_004bb9b0(float p_dt); // update the 2D overlays

	int m_unk0x04; // 0x04
};

#endif // PAUSEMODE_H
