#ifndef AICONTROLLER_H
#define AICONTROLLER_H

#include "generalmobile.h"

#include "objectfactory.h"
#include "inputstate.h"

class cCheckPointSupervisor;

// Unit 0x453320 - 0x454be0: the racing AI controller object. The factory registers it under the
// string "cBergAIObject" (0x543564), which is the name the game uses; it is called cAIController
// here; the character AI of the Berg (bergai.h cLegoBergRacer, unit 0x43ddd0, base class cLegoRacer
// 0x4484b0, which names its objects "cBergAIObject" too) is a different class.
//
// It is the AI driver of one car: every few frames it looks at the AI track (cAISupervisor, parent
// of the cAISection / cAIQuad description), picks the other cars / objects close to its car, decides
// whether to steer around or away from the most important one, and writes steering and button state
// into its 4-byte input (m_input), which the car reads. It, cMechAIObject (mechai.h), cCarAIObject (carai.h) and
// cBonusAIObject (bonusai.h) derive from cLegoAIObject below (PS2 vtables).
//
// cAISupervisor::RegisterObject creates one of these by class name and then fills in m_supervisor,
// m_car and m_unk0x64. The supervisor keeps its agents as cAIObject; PerceiveEnvironment, ApproxCollisionPredict and
// FindQuadrant are members of it that were compiled into the AI supervisor unit (aitrack.cpp).

class cAISupervisor;
class cAISection;
class cUnk0x5544a4;
struct cRaceManager;

// One object near an AI car, see cAIController::PerceiveEnvironment.
struct sAINear {
	float m_dist;       // 0x00 distance to the car
	float m_dot;        // 0x04 cosine of the angle to the car's forward vector
	cAtomPhysics* m_body;   // 0x08 the other object's body
};

// The 4-byte control state of a car (built by 0x427470; m_flags bit 0: accelerate, bit 1: brake /
// reverse, bit 2: set while the car is being reset, bit 3: cleared when m_unk0x2d8 runs out): inputstate.h sRawInput (PS2 cControlData).

// Pair passed as the data of the "PLAYER DEMANDS WEAPON" event.
struct sAIEventData {
	cObject* m_racer;
	int m_weaponType;
};

// cObjectControl AIData (the object class the AI sees): 3 is set on a racer's car (unk447190.cpp),
// 5 by checkpoint.cpp; 0 is the default, avoided as an obstacle; 1 (bricks, wheels, the HUD arrow) is
// left out of the AI's perception; 2 weapon pickups (weaponpickup.cpp); 4 weapons in flight (corkscrew,
// slizer disk, tornado); 6 figures and walkers (minifig, mech, berg). UNSURE-NAME
enum eAIData {
	tAIDataObstacle = 0,
	tAIDataIgnored = 1,
	tAIDataPickup = 2,
	tAIDataRacerCar = 3,
	tAIDataWeapon = 4,
	tAIDataCheckpoint = 5,
	tAIDataWalker = 6
};

// cCarAIObject::m_unk0x2c8 and cLegoAIObject::m_unk0x260 (cBonusAIObject uses 0, 1, 3, 7), what the car is doing (named from the handlers UpdateObject runs and the input bits
// it sets: 0 accelerate, 1 brake, 2 reverse). No PS2 enum. UNSURE-NAME
enum eCarAIState {
	tCarAIStateWaiting = 0,         // before the start
	tCarAIStateDriving = 1,         // following the track
	tCarAIStateAvoiding = 2,        // timed obstacle avoidance
	tCarAIStateFollowing = 3,       // Following()
	tCarAIStateStopping = 5,        // braking before backing out
	tCarAIStateReversing = 6,       // backing out of a stuck position
	tCarAIStateRecovering = 7,      // steering back to the quad
	tCarAIStateMovingToPoint = 9,   // DoMoveToPoint()
	tCarAIStateAvoidingToPoint = 10 // timed avoidance, then back to the point
};

// cAIObject::FindQuadrant's result: where a direction lies about a reference, in 90 degree sectors (names after
// the function's rotated left / right vectors). UNSURE-NAME
enum eAIQuadrant {
	tAIQuadrantAhead = 0,
	tAIQuadrantLeft = 1,
	tAIQuadrantBehind = 2,
	tAIQuadrantRight = 3,
	tAIQuadrantNone = 4
};

// cAIController / cMechAIObject::m_state (the values 5 and 6 are only read, so they stay numbers). UNSURE-NAME
enum eAIState {
	tAIStateWaiting = 0,    // counting down to the start
	tAIStateDriving = 1,    // following the track
	tAIStateAvoiding = 2,   // timed avoidance manoeuvre
	tAIStateRecovering = 7  // steering back to the quad
};

// The AI driver classes (PS2 vtables, Car AI.cpp / Mech AI.cpp / Berg AI.cpp / Bonusgame AI.cpp):
//   cObject -> cAIObject -> cLegoAIObject -> cBergAIObject (cAIController here), cMechAIObject, cCarAIObject,
//   cBonusAIObject.
// cMechAIObject and cAIController are SIBLINGS on cLegoAIObject: on PS2 each has its own InitialiseObject /
// ResetObject / StartSequenceInitiated / PinkMe; the PC linker folded their identical InitialiseObject (0x459950) and
// Recovering copies. Neither cAIObject nor cLegoAIObject is constructed on its own (their vtables do not exist on
// PC); the supervisor keeps its agents as cAIObject (aitrack.cpp). PerceiveEnvironment, ApproxCollisionPredict and
// FindQuadrant are cAIObject members compiled into the AI supervisor unit (PS2 AI System.cpp, our aitrack.cpp).
// Member split cAIObject / cLegoAIObject: the AI System members (car, input, supervisor, section, the near list)
// are cAIObject's; cLegoAIObject's EndCutScene (0x4534b0) writes 0x260 / 0x26c and its HasAIReachedTarget
// (0x455d10) reads 0x2a4; cBonusAIObject (0x2b4) owns 0x2a8 - 0x2b0, so cLegoAIObject ends at 0x2a8.
class cAIObject : public cObject {
public:
	cAIObject(sObjectDesc* p_desc) : cObject(tGeneral, p_desc, 0) {}

	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int ReInitialisable() { return 1; } // VTable0x14: slot 5, 0x403920 (shared, not annotated)
	virtual int UpdateObject(float p_time) = 0; // VTable0x18: slot 6: the per-frame update
	// New slots (PS2 cAIObject vtable).
	virtual void ResetObject() = 0;        // slot 20 (VTable0x50)
	virtual int GetObjectSize() = 0;       // slot 21 (VTable0x54)

	// Compiled into the AI supervisor unit (aitrack.cpp).
	void PerceiveEnvironment();                                 // collect the objects near the car
	float ApproxCollisionPredict(Vector& p_target, float p_radius); // lateral distance / width
	int FindQuadrant(const Vector& p_pos, const Vector& p_dir, const Vector& p_axis); // region 0 - 4 of p_dir about p_pos +- 45 degrees

	// The AI subsystem's vector helpers, shared by the AI units (they were file-local twins in
	// aicontroller.cpp / mechai.cpp / bonusai.cpp / carai.cpp). The PS2 build inlines them at every
	// site, so its link map names none of them; they are statics of the AI base class because they
	// do not use `this` and every AI class can reach them. The Dot order is the AI code's own
	// (z first), not Vector::Dot's.
	static float FUN_inline_Dot(const Vector& p_a, const Vector& p_b)
	{
		return ((p_a.m_z * p_b.m_z) + (p_a.m_x * p_b.m_x)) + (p_a.m_y * p_b.m_y);
	}
	static float FUN_inline_LenXZ(const Vector& p_v)
	{
		return p_v.m_z * p_v.m_z + p_v.m_x * p_v.m_x;
	}
	// Cross product with the up axis (0, 1, 0): the multiplies by the constants fold late, so the
	// original keeps a 0.0 on the x87 for the z and x components (x87a).
	static void FUN_inline_Perp(Vector& p_out, Vector p_dir)
	{
		Vector up;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		p_out.m_z = -(up.m_y * p_dir.m_x) + up.m_x * p_dir.m_y;
		p_out.m_y = up.m_z * p_dir.m_x - up.m_x * p_dir.m_z;
		p_out.m_x = up.m_y * p_dir.m_z - up.m_z * p_dir.m_y;
	}
	// An element of a rotation matrix, returned as a float (the original copies the columns
	// through the FPU).
	static float FUN_inline_MGet(Matrix* p_m, int p_r, int p_c)
	{
		return p_m->m_m[p_r][p_c];
	}

	cGeneralMobile* m_car;       // 0x58 the controlled car
	sRawInput m_input;            // 0x5c the output: steering and buttons
	cAISupervisor* m_supervisor; // 0x60
	int m_unk0x64;               // 0x64 (the last argument of RegisterObject)
	cAISection* m_section;       // 0x68 the section the car is in (0 = none)
	int m_quad;                  // 0x6c the quad of that section
	float m_radiusSq;            // 0x70 squared search radius of PerceiveEnvironment (1400.0)
	sAINear m_near[32];          // 0x74 sorted by m_dot, largest first
	int m_nearCount;             // 0x1f4
};

// SIZE 0x2a8
class cLegoAIObject : public cAIObject {
public:
	cLegoAIObject(sObjectDesc* p_desc) : cAIObject(p_desc) {}

	// New slots (PS2 cLegoAIObject vtable).
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void SwitchingToAIControl() {}                   // slot 22 (VTable0x58)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void StartSequenceInitiated() {}                 // slot 23 (VTable0x5c)
	virtual void PinkMe() = 0;                               // slot 24 (VTable0x60): put the car back on the track
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void BeginCutScene(Vector& p_a, Vector& p_b) {}  // slot 25 (VTable0x64)
	// FUNCTION: LEGORACERS2 0x4534b0 FOLDED
	virtual void EndCutScene()
	{
		m_unk0x260 = tCarAIStateDriving;
		m_unk0x26c = 0;
	}
	// FUNCTION: LEGORACERS2 0x455d10 FOLDED
	virtual int HasAIReachedTarget() { return m_aiReachedTarget; } // 0x455d10 (folded with cCarAIObject's)

	int m_tick;                  // 0x1f8 frame counter; the work is spread over it
	Vector m_savedPos;           // 0x1fc car position saved every 2 s
	Quaternion m_savedRot;       // 0x208 car orientation saved every 2 s
	int m_hasSaved2;             // 0x218 nonzero: use m_savedPos2 / m_savedRot2 to respawn
	Vector m_savedPos2;          // 0x21c
	Quaternion m_savedRot2;      // 0x228
	int m_unk0x238;              // 0x238 counter (cCarAIObject: reset after 2)
	float m_unk0x23c;            // 0x23c countdown to the next save (2.0)
	float m_unk0x240;            // 0x240 AI skill (copied from the game state)
	float m_unk0x244;            // 0x244 0.3
	float m_unk0x248;            // 0x248 1.0
	float m_unk0x24c;            // 0x24c AI skill again
	float m_unk0x250;            // 0x250 1.0
	float m_unk0x254;            // 0x254 speed limit
	float m_unk0x258;            // 0x258 (bonus: steering timer)
	float m_unk0x25c;            // 0x25c
	int m_unk0x260;              // 0x260
	float m_unk0x264;            // 0x264 (bonus: speed)
	float m_unk0x268;            // 0x268 (bonus: stuck timer)
	int m_unk0x26c;              // 0x26c 1 while a respawn / reposition is under way
	cAISection* m_lastSection;   // 0x270 section of the previous update
	int m_lastQuad;              // 0x274
	Vector m_dir;                // 0x278 the direction to steer to (avoidance manoeuvre / track)
	cAtomPhysics* m_target;          // 0x284 body of the object being avoided
	Vector m_unk0x288;           // 0x288
	Vector m_unk0x294;           // 0x294
	int m_unk0x2a0;              // 0x2a0
	int m_aiReachedTarget;              // 0x2a4 nonzero: the AI reached its target
};

// SIZE 0x2e8
// VTABLE: LEGORACERS2 0x531f30
class cAIController : public cLegoAIObject {
public:
	cAIController(sObjectDesc* p_desc); // 0x453480

	virtual void InitialiseObject();       // slot 4: the same body as cMechAIObject's (folded into 0x459950)
	virtual int UpdateObject(float p_time);  // VTable0x18: slot 6: the per-frame update, returns 1 (0x453640)
	virtual void ResetObject();            // 0x453500: reset the controller state
	virtual int GetObjectSize();           // 0x4534d0 (out of line)
	virtual void StartSequenceInitiated(); // 0x453620
	virtual void PinkMe();                 // 0x454790: put the car back on the track (respawn)

	void Recovering();                   // state 7 handling: the same body as cMechAIObject's (folded)
	void DecideWhereToGo(float p_time);       // steering decision, writes m_input
	void ExaminePerception();                   // choose the object to steer around
	int DoObstacleAvoid();                    // avoid a car (class 0): 1 = a manoeuvre was started
	int DoCheckpointInteraction();                    // avoid a bonus object (class 5)
	void CheckpointTest(float p_time);       // choose the driving direction along the track
	void FUN_00454b00();                   // use a weapon

	// The same members as cMechAIObject's (mechai.h; Berg AI.cpp is a copy of Mech AI.cpp).
	float m_unk0x2a8;            // 0x2a8 manoeuvre timer
	int m_unk0x2ac;              // 0x2ac
	int m_state;                 // 0x2b0 1 = following the track, 2/5/6 = timed manoeuvre, 7 = recovering
	float m_speed;               // 0x2b4 length of the car's velocity
	float m_unk0x2b8;            // 0x2b8
	float m_unk0x2bc;            // 0x2bc
	float m_unk0x2c0;            // 0x2c0 time spent in the same quad
	int m_unk0x2c4;              // 0x2c4
	Vector m_vel;                // 0x2c8 the car's velocity, normalised
	int m_forward;               // 0x2d4 nonzero: driving along the track direction
	float m_unk0x2d8;            // 0x2d8
	float m_unk0x2dc;            // 0x2dc
	float m_unk0x2e0;            // 0x2e0
	float m_unk0x2e4;            // 0x2e4
};

// VTABLE: LEGORACERS2 0x531f20
class cRegisterBergAIObject : public cObjectFactory {
public:
	cRegisterBergAIObject(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x453450
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cAIController((sObjectDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x543560;

#endif // AICONTROLLER_H
