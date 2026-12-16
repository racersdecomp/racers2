#ifndef SCRIPTTRIGGER_H
#define SCRIPTTRIGGER_H

#include "unk5331f0.h"

class cEventList;

// Unit 0x47e7d0 - 0x47ee30: cScriptTrigger, a game object (type 11, size 0x188) that watches the
// player: when the player car (the object the FFSND singleton cTriggerManager points at) is inside
// the sphere (m_pos, radius) and presses a button, it starts the cutscene named by m_name1 (or
// m_name2) and shows the singleton's marker light above the cutscene's actor. Names of the members
// are guesses.

// The cutscene unit 0x47ee30 - 0x480360 (cEventList, cEventList::Create / Destroy).

// Something with a vtable whose slot 5 returns a position (the body at +0x58 of the player's
// +0x1e8 object, and the cAtomPhysics of an object).
class cPosSource {
public:
	virtual void IsMobile();
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos();
};

// The object the singleton's +0x5c points at.
class cTriggerPlayerObj {
public:
	char m_unk0x00[0x58];
	cPosSource m_unk0x58;
};

class cTriggerPlayer {
public:
	char m_unk0x00[0x64];
	int m_unk0x64;                   // 0x64
	int m_unk0x68;                   // 0x68
	char m_unk0x6c[0x1e8 - 0x6c];
	cTriggerPlayerObj* m_unk0x1e8;   // 0x1e8
};

// The game state object at 0x554470 is cSecondaryManager (unk554470.h; +0x58 is the game mode, 9 = racing).


// The object at 0x554484 (PlayStoryContinuationScript): startlights.h.

// gpControlInterface seen with the method that reads the buttons.
class cUnk0x54a330Ext {
public:
	void ReadController(cTriggerPlayer* p_player, void* p_out, int p_a, int p_b) // (controller.h)
	{
		((cControlInterface*) this)->ReadController((cObject*) p_player, *((sRawInput*) p_out), p_a, p_b);
	}
};

// Description of a script trigger: the object description head, then the class-specific fields.
// SIZE 0x148
struct sScriptTriggerDesc : public sInitCObject { // 0x00 head = PS2 sInitCObject (op128)
	Vector m_pos;         // 0x34
	float m_radius;      // 0x40
	sFileName m_name1;   // 0x44
	sFileName m_name2;   // 0xc4
	int m_unk0x144;      // 0x144
};

// UNSURE-NAME: states of cScriptTrigger::m_state, named after what the code does in each.
enum eScriptTriggerState {
	tTriggerStateWaiting = 0,
	tTriggerStateRunning = 1,
	tTriggerStateCoolingDown = 2
};

// SIZE 0x188
// VTABLE: LEGORACERS2 0x533260
class cScriptTrigger : public cObject {
public:
	cScriptTrigger(sScriptTriggerDesc* p_desc);

	void InitialiseObject();      // slot 4: look the cutscenes up
	int UpdateObject(float p_dt); // VTable0x18: slot 6: update
	void ShutDownObject();      // slot 7: release the cutscenes
	void Render();      // slot 12 (0x30): draw the marker light

	void Activate();

	Vector m_pos;              // 0x58
	float m_radiusSq;         // 0x64
	sFileName m_name1;        // 0x68
	cEventList* m_cutscene1;   // 0xe8
	sFileName m_name2;        // 0xec
	cEventList* m_cutscene2;   // 0x16c
	cEventList* m_active;      // 0x170
	eScriptTriggerState m_state;              // 0x174 0 = waiting, 1 = running, 2 = cooling down
	int m_unk0x178;           // 0x178
	int m_unk0x17c;           // 0x17c
	float m_timer;            // 0x180
	int m_unk0x184;           // 0x184
};

// VTABLE: LEGORACERS2 0x5332b0
class cRegisterScriptTrigger : public cObjectFactory {
public:
	cRegisterScriptTrigger(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x47ee00
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cScriptTrigger((sScriptTriggerDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x54868c;

#endif // SCRIPTTRIGGER_H
