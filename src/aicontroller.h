#ifndef AICONTROLLER_H
#define AICONTROLLER_H

#include "generalmobile.h"

#include "checkpoint.h"
#include "objectfactory.h"

// Unit 0x453320 - 0x454be0: the racing AI controller object. The factory registers it under the
// string "cBergAIObject" (0x543564), which is the name the game uses; it is called cAIController
// here because other branches use cBergAIObject for the character AI of the Berg (unit 0x43ddd0,
// base class 0x4484b0), which is a different class.
//
// It is the AI driver of one car: every few frames it looks at the AI track (cAISupervisor, parent
// of the cAISection / cAIQuad description), picks the other cars / objects close to its car, decides
// whether to steer around or away from the most important one, and writes steering and button state
// into its 4-byte input (m_input), which the car reads. The classes cBonusAIObject (0x454be0),
// cCarAIObject (0x455ae0) and cMechAIObject (0x4597b0) are siblings with the same size / slot
// layout (28 vtable slots, 0x2e8 bytes) and probably derive from this class: their vtables point at
// 0x4534b0 (slot 26) and 0x455d10 (slot 27) and, for Mech, at the same slot 0 / slot 4 code as this
// class. The slot 4 function (0x459950) and slot 27 (0x455d10) of this class were folded by the
// linker into copies that live in other units; they are written out here (unannotated).
//
// cAISupervisor::FUN_004b60d0 creates one of these by class name and then fills in m_supervisor,
// m_car and m_unk0x64. aisupervisor.h's sAIAgent is a typedef of this class; FUN_004b6fa0,
// FUN_004b7250 and FUN_004b73d0 are members of this class that were compiled into the AI supervisor
// unit (aisupervisor.cpp).

class cAISupervisor;
class cAISection;
class cUnk0x5544a4;
struct sUnk0x554474;

// One object near an AI car, see cAIController::FUN_004b6fa0.
struct sAINear {
	float m_dist;       // 0x00 distance to the car
	float m_dot;        // 0x04 cosine of the angle to the car's forward vector
	cUnk0x54* m_body;   // 0x08 the other object's body
};

// The 4-byte control state of a car. Built by 0x427470 (zeroes bytes 0 - 3 in total).
// SIZE 0x04
struct sAIInput {
	sAIInput();                   // 0x427470

	unsigned char m_unk0x00;      // 0x00
	unsigned char m_flags;        // 0x01 bit 0: accelerate, bit 1: brake / reverse, bit 2: set while the
	                              //      car is being reset, bit 3: cleared when m_unk0x2d8 runs out
	signed char m_steer;          // 0x02 -127 .. 127
	unsigned char m_unk0x03;      // 0x03
};

// Views of objects of other units that this class reads.
// The race state at +0x64 of the object behind 0x554474 is the cCheckPointSupervisor.
struct sAIRaceView {
	char m_unk0x00[0x64];
	cCheckPointSupervisor* m_checkPoints; // 0x64
};

// The racing car as the AI sees it: a cGeneralMobile with the owner link at 0x39c (the object
// passed as the event data of "PLAYER DEMANDS WEAPON" / "PLAYER FIRES WEAPON").
struct sAICarView : public cGeneralMobile {
	char m_unk0x180[0x39c - 0x180];
	int m_unk0x39c; // 0x39c
};

// Pair passed as the data of the "PLAYER DEMANDS WEAPON" event.
struct sAIEventData {
	int m_a;
	int m_b;
};

// SIZE 0x2e8
// VTABLE: LEGORACERS2 0x531f30
class cAIController : public cObject {
public:
	cAIController(sObjectDesc* p_desc); // 0x453480

	virtual void FUN_004a2f10();           // slot 4: copies the AI skill into 0x240 / 0x24c, then VTable0x50 (0x459950 folded)
	virtual int VTable0x14() { return 1; } // slot 5, 0x403920 (shared, not annotated)
	virtual int VTable0x18(float p_time);  // slot 6: the per-frame update, returns 1 (0x453640)
	// New slots of this class. Derived classes override 0x50, 0x54, 0x5c, 0x60 and 0x6c.
	virtual void VTable0x50();             // 0x453500: reset the controller state
	// FUNCTION: LEGORACERS2 0x4534d0
	virtual int VTable0x54() { return sizeof(*this); }
	virtual void VTable0x58() {}           // 0x4038d0
	virtual void VTable0x5c();             // 0x453620
	virtual void VTable0x60();             // 0x454790: put the car back on the track (respawn)
	virtual void VTable0x64(int, int) {}   // 0x4038e0
	virtual void VTable0x68();             // 0x4534b0
	virtual int VTable0x6c() { return m_unk0x2a4; } // 0x455d10 (folded)

	void FUN_00453a60(float p_time);       // steering decision, writes m_input
	void FUN_00454070();                   // choose the object to steer around
	int FUN_004541f0();                    // avoid a car (class 0): 1 = a manoeuvre was started
	int FUN_004544a0();                    // avoid a bonus object (class 5)
	void FUN_00454990(float p_time);       // choose the driving direction along the track
	void FUN_00454b00();                   // use a weapon
	void FUN_0045a4e0();                   // state 7 handling, in the cMechAIObject unit (not decompiled)

	// Compiled into the AI supervisor unit (aisupervisor.cpp).
	void FUN_004b6fa0();                                 // collect the objects near the car
	float FUN_004b7250(sVec3* p_target, float p_radius); // lateral distance / width
	int FUN_004b73d0(sVec3* p_pos, sVec3* p_dir, sVec3* p_axis); // region 0 - 4 of p_dir about p_pos +- 45 degrees

	cGeneralMobile* m_car;       // 0x58 the controlled car
	sAIInput m_input;            // 0x5c the output: steering and buttons
	cAISupervisor* m_supervisor; // 0x60
	int m_unk0x64;               // 0x64 (the last argument of FUN_004b60d0)
	cAISection* m_section;       // 0x68 the section the car is in (0 = none)
	int m_quad;                  // 0x6c the quad of that section
	float m_radiusSq;            // 0x70 squared search radius of FUN_004b6fa0 (1400.0)
	sAINear m_near[32];          // 0x74 sorted by m_dot, largest first
	int m_nearCount;             // 0x1f4
	int m_tick;                  // 0x1f8 frame counter 0 - 24; the work is spread over it
	sVec3 m_savedPos;            // 0x1fc car position saved every 2 s
	sQuat m_savedRot;            // 0x208 car orientation saved every 2 s
	int m_hasSaved2;             // 0x218 nonzero: use m_savedPos2 / m_savedRot2 to respawn
	sVec3 m_savedPos2;           // 0x21c
	sQuat m_savedRot2;           // 0x228
	float m_unk0x238;            // 0x238
	float m_unk0x23c;            // 0x23c countdown to the next save (2.0)
	float m_unk0x240;            // 0x240 AI skill (copied from the game state)
	float m_unk0x244;            // 0x244 0.3
	float m_unk0x248;            // 0x248 1.0
	float m_unk0x24c;            // 0x24c AI skill again
	float m_unk0x250;            // 0x250 1.0
	float m_unk0x254;            // 0x254 speed limit
	int m_unk0x258;              // 0x258
	int m_unk0x25c;              // 0x25c
	int m_unk0x260;              // 0x260
	int m_unk0x264;              // 0x264
	int m_unk0x268;              // 0x268
	int m_unk0x26c;              // 0x26c 1 while a respawn / reposition is under way
	cAISection* m_lastSection;   // 0x270 section of the previous update
	int m_lastQuad;              // 0x274
	sVec3 m_dir;                 // 0x278 the direction to steer to (avoidance manoeuvre / track)
	cUnk0x54* m_target;          // 0x284 body of the object being avoided
	int m_unk0x288[7];           // 0x288 .. 0x2a3 unknown
	int m_unk0x2a4;              // 0x2a4
	float m_unk0x2a8;            // 0x2a8 manoeuvre timer
	int m_unk0x2ac;              // 0x2ac
	int m_state;                 // 0x2b0 1 = following the track, 2/5/6 = timed manoeuvre, 7 = recovering
	float m_speed;               // 0x2b4 length of the car's velocity
	float m_unk0x2b8;            // 0x2b8
	float m_unk0x2bc;            // 0x2bc
	float m_unk0x2c0;            // 0x2c0 time spent in the same quad
	int m_unk0x2c4;              // 0x2c4
	sVec3 m_vel;                 // 0x2c8 the car's velocity, normalised
	int m_forward;               // 0x2d4 nonzero: driving along the track direction
	float m_unk0x2d8;            // 0x2d8
	float m_unk0x2dc;            // 0x2dc
	float m_unk0x2e0;            // 0x2e0
	float m_unk0x2e4;            // 0x2e4
};

// VTABLE: LEGORACERS2 0x531f20
class cAIControllerFactory : public cObjectFactory {
public:
	cAIControllerFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x453450
};

#endif // AICONTROLLER_H
