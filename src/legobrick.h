#ifndef LEGOBRICK_H
#define LEGOBRICK_H

#include "generalmobile.h"
#include "name.h"
#include "objflags.h"

// Unit 0x43e9f0 - 0x440610: the bricks that fly off a damaged car. cCarBrickManager is the manager owned
// by a cLegoCar (cLegoCar::m_unk0x298); it builds one cLegoCarBrick per brick of the car's layout, takes
// them off the car (DetatchBrickFromCar), puts them back (AttatchBrickToCar) and keeps a ring of the most recent
// ones (gDetachedBricksManager). The names are guesses from behaviour.

class cLegoCar;
class cLegoCarBrick;
struct sInitLegoCarBrick;
class cCarBrickManager;
class cLegoUniqueBlocks;

// Description of the car's brick sub-object (cCarBrickManager, legobrick.cpp), 0x3c bytes. The original passes a
// header it does not use (two name temporaries are built and dropped, 0x440e39) and builds its own.
// SIZE 0x3c
struct sInitCarBrickManager : public sInitCObject { // 0x00 head as base (PS2 sInitX pattern, op128)
	sInitCarBrickManager(const sInitCObject& p_unused, int p_layout, cLegoCar* p_car)
		: sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)), m_layout(p_layout),
		  m_car(p_car)
	{
	}

	int m_layout;           // 0x34
	cLegoCar* m_car;        // 0x38
};

// One brick of a car layout.
// SIZE 0x14
struct sBrickEntry {
	Vector m_pos;    // 0x00 position on the car
	int m_brickId;  // 0x0c index in the unique brick list (cLegoUniqueBlocks)
	int m_rot;      // 0x10 rotation index 0 - 3 (quarter turns about y)
};

// The layout of a car (cLegoCar::m_unk0x294): the entries start at 0x24; the last one is the car body.
struct sBrickList {
	int m_count;              // 0x00
	char m_unk0x04[0x20];     // 0x04 (0x14 and 0x20 are floats; the box of the car)
	sBrickEntry m_entries[1]; // 0x24
};

// The four rotations a brick can have: quarter turns about y (index 0..3). A function-local static
// of 0x43f9b0 and of 0x440070 (each has its own copy; the empty destructor is registered with atexit).
struct sBrickRotations {
	sBrickRotations()
	{
		m_q[0].m_x = 0.0f;
		m_q[0].m_y = 0.0f;
		m_q[0].m_z = 0.0f;
		m_q[0].m_w = 1.0f;
		m_q[1].m_x = 0.0f;
		m_q[1].m_y = 0.70711f;
		m_q[1].m_z = 0.0f;
		m_q[1].m_w = 0.70711f;
		m_q[2].m_x = 0.0f;
		m_q[2].m_y = 1.0f;
		m_q[2].m_z = 0.0f;
		m_q[2].m_w = 0.0f;
		m_q[3].m_x = 0.0f;
		m_q[3].m_y = 0.70711f;
		m_q[3].m_z = 0.0f;
		m_q[3].m_w = -0.70711f;
	}
	~sBrickRotations() {}

	Quaternion m_q[4];
};

// A flying brick. A cGeneralMobileFadable with a pending impulse and a state word.
// m_unk0x1b0: bit 0 = on the car, bit 1 = coming back (timer), bit 2 = loose (physics), bit 3 = done,
// bit 4 = fading in.
// SIZE 0x1c0
// VTABLE: LEGORACERS2 0x53150c cObject
// VTABLE: LEGORACERS2 0x5314bc cMobilePhysics
class cLegoCarBrick : public cGeneralMobileFadable {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cLegoCarBrick(sInitLegoCarBrick& p_desc); // 0x43f870, out of line

	void InitialiseObject();               // slot 4: 0x43f920
	int UpdateObject(float p_time);      // VTable0x18: slot 6: 0x43f9b0
	void ShutDownObject();               // slot 7: 0x43f970
	int UpdatePhysics();                  // slot 8: 0x4401e0 (also cMobilePhysics's slot 0x2c)
	int PreparePhysics();                  // slot 9: 0x43ffc0 (also cMobilePhysics's slot 0x30)
	// GetObjectSize on the PS2 (multidef there: an in-class definition); a virtual slot 20.
	// FUNCTION: LEGORACERS2 0x43f910
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50
	void CollisionEffectCallBack(cCollisionInfo* p_contact);    // cMobilePhysics slot 4: 0x4402b0 (a spark where the brick hits)

	void FUN_0043ffe0();               // clear the pending impulse
	void ManageTextureAnimation(int p_flag, cLegoCar* p_car); // tell the car's shell code about the model
	Vector* GetInitPosition() const;                // the layout entry's position
	Quaternion* FUN_00440070();             // the rotation of the entry

	cCarBrickManager* m_unk0x18c;     // 0x18c the manager (from the description, +0xf0)
	sBrickEntry* m_initPosition;      // 0x190 the layout entry (from the description, +0xf4)
	Vector m_unk0x194;             // 0x194 pending force
	Vector m_unk0x1a0;             // 0x1a0 pending velocity
	unsigned int m_unk0x1ac;      // 0x1ac pending: bit 0 force, bit 1 velocity
	unsigned int m_unk0x1b0;      // 0x1b0 state
	float m_unk0x1b4;             // 0x1b4 time since it came loose
	float m_unk0x1b8;             // 0x1b8 time left (coming back)
	int m_unk0x1bc;               // 0x1bc
};

// The ring of the last 16 bricks that came loose (PS2 gDetachedBricksManager at 0x56d100).
// SIZE 0x44
class cDetachedBricksManager {
public:
	static const float m_SleepTime; // PS2 cDetachedBricksManager::m_SleepTime (0x531458): a loose brick rests this long
	static const float m_FadeTime;  // PS2 cDetachedBricksManager::m_FadeTime (0x53145c): and is gone at this age

	cDetachedBricksManager();                    // 0x43eab0
	// PS2 names (dead-stripped there, so the void returns come from the PC code)
	void Clear();                             // 0x43eac0
	void AddBrick(cLegoCarBrick* p_brick);    // 0x43eae0 marks the one it replaces
	void RemoveBrick(cLegoCarBrick* p_brick); // 0x43eb10

	cLegoCarBrick* m_items[16]; // 0x00
	unsigned int m_head;     // 0x40
};

// The brick manager of a car. Description (read by the constructor): +0x34 the layout, +0x38 the car.
// SIZE 0x78
// VTABLE: LEGORACERS2 0x531460
class cCarBrickManager : public cObject {
public:
	cCarBrickManager(sInitCarBrickManager* p_desc); // 0x43eb40, out of line

	void InitialiseObject();               // slot 4: 0x43eb90, build the bricks
	int UpdateObject(float p_time);      // VTable0x18: slot 6: 0x43f430, count down the returning bricks
	void ShutDownObject();               // slot 7: 0x43f250, release them
	// The car body entry of InitialiseObject: shell model, shadow and shadow size (legobrick.cpp). UNSURE-NAME: no PS2
	// symbol (MW inlines it); op93 c2 --inltrace: this level is what makes the original call Vector::Min / Max there.
	inline void InitialiseBody(sBrickEntry* p_entry, cLegoUniqueBlocks* p_unique);

	void DetatchAllBricks(float p_a);      // take off every brick that is on the car
	int DetatchNextBrick(float p_a);       // take off the first brick on the car
	int AttatchNextBrick(float p_a);       // put back the last loose brick
	void DetatchBrickFromCar(int p_index, float p_unused); // take brick p_index off the car
	void AttatchBrickToCar(int p_index, float p_time);   // put brick p_index back (p_time != 0: it comes back over time)

	cLegoCar* m_unk0x58;        // 0x58 the car
	sBrickList* m_unk0x5c;      // 0x5c the layout
	int m_unk0x60;              // 0x60 number of bricks (the car body is not counted)
	cLegoCarBrick** m_unk0x64;     // 0x64 the bricks (one slot per layout entry)
	int m_unk0x68;              // 0x68 the car's model while the shell model is in use
	int m_unk0x6c;              // 0x6c
	int m_unk0x70;              // 0x70 bricks on the car
	int m_unk0x74;              // 0x74
};

#endif // LEGOBRICK_H
