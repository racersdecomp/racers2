#ifndef ATTRACTMODE_H
#define ATTRACTMODE_H

#include "gameview.h"
#include "objectlist.h"

// Short object description: the flags and names at the start of sObjectDesc, 0x34 bytes. The
// objects of this unit are built from a static one. (The same shape as pausemode.h's
// sObjectDescHeader and objectlist.h's sObjectDescHeader.)
struct sModeObjectDesc {
	sModeObjectDesc(unsigned int p_flags, const String24& p_name, const String24& p_parentName)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	unsigned int m_flags;  // 0x00
	String24 m_name;        // 0x04
	String24 m_parentName;  // 0x1c
};

// Idle / attract mode: after 45 seconds without input on the front end it starts one of five
// demo races (the table at 0x53e390), then shows a text prompt (string 0x2b) while it runs. The
// name and the meaning of the states are guesses from behaviour. It is built by the game-mode
// setup code (0x40739c) and stored in a global; it has no factory.
// States: 0 idle off, 1 waiting for the timer, 2 demo running, 3 unused.
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x52f4c0
class cDemoManager : public cObject {
public:
	cDemoManager();
	virtual ~cDemoManager();
	void InitialiseObject() { cObject::InitialiseObject(); }  // slot 4, 0x43a3c0 (shared jmp thunk)
	virtual int UpdateObject(float p_dt);               // VTable0x18: slot 6, 0x406b30
	void ShutDownObject() { cObject::ShutDownObject(); }  // slot 7, 0x4ba270 (shared jmp thunk)

	int StateCountdown(float p_dt);  // state 1: count down the timer
	int StateActive(float p_dt);  // state 2: show or hide the prompt
	int StateMenu(int p_a);  // state 3 (a folded `return 1`; the front-end calls it with an int)
	void StartDemoRace();           // start the next demo
	void Sleep();           // go to state 0
	void StartTimer();           // go to state 1
	void ResetTimer();           // restart the timer

	int m_state;        // 0x58
	int m_demoIndex;    // 0x5c next entry of the demo table, 0 - 4
	float m_timer;      // 0x60 seconds left
	cTextString* m_text;   // 0x64
	int m_unk0x68;          // 0x68 not used by this unit (the original allocates 0x6c bytes: 0x407250)
};

#endif // ATTRACTMODE_H
