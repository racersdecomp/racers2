#ifndef SPINNER_H
#define SPINNER_H

#include "objectlist.h"
#include "maths.h"
#include "objectfactory.h"

// Description of a cSpinner (PS2 sInitSpinner). The corkscrew's is stored straight into a global (0x4835e0): the head is
// copied from a temporary, the two vectors from inline-built temporaries, the floats as immediates.
// SIZE 0x60
struct sInitSpinner : public sInitCObject {
	sInitSpinner(const sInitCObject& p_head, const Vector& p_axis, float p_speed, const Vector& p_direction,
		float p_range, float p_moveSpeed, float p_start)
		: sInitCObject(p_head), m_axis(p_axis), m_speed(p_speed), m_direction(p_direction), m_range(p_range),
		  m_moveSpeed(p_moveSpeed), m_start(p_start)
	{
	}

	Vector m_axis;           // 0x34 spin axis
	float m_speed;          // 0x40 spin speed (revolutions per second at 60 frames per second?)
	Vector m_direction;      // 0x44 direction of the back-and-forth movement
	float m_range;          // 0x50 movement range (offsets are kept in 0 .. m_range)
	float m_moveSpeed;      // 0x54 movement speed
	float m_start;          // 0x58 starting offset
	int m_unk0x5c;           // 0x5c (not set by the initialiser)
};

// Object that spins its parent about an axis and moves it back and forth, 0x90 bytes. The name is
// the factory's ("cSpinner", 0x54acd0).
// VTABLE: LEGORACERS2 0x536b2c
class cSpinner : public cObject {
public:
	virtual void ShutDownObject(); // out of line (PS2)
	cSpinner(sInitSpinner* p_desc);

	void InitialiseObject();         // vtable+0x10
	int UpdateObject(float p_dt); // VTable0x18: vtable+0x18: the per-frame update, returns 1

	void CalculateRotationQuat();

	sInitSpinner* FUN_inline_Desc() { return (sInitSpinner*) m_desc; }
	cAtomPhysics* FUN_inline_Body() { return m_parent->m_pPhysicsObject; }

	Vector m_axis;      // 0x58
	float m_speed;     // 0x64
	float m_angle;     // 0x68 rotation per frame
	Quaternion m_rot;       // 0x6c rotation per frame
	int m_direction;   // 0x7c 1 / -1, 0 when not moving
	float m_offset;    // 0x80
	Vector m_basePos; // 0x84
};

// Factory registered as "cSpinner" (gRegisterSpinner).
// VTABLE: LEGORACERS2 0x536b84
class cRegisterSpinner : public cObjectFactory {
public:
	cRegisterSpinner() : cObjectFactory("cSpinner") {}

	// FUNCTION: LEGORACERS2 0x4d7860
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSpinner((sInitSpinner*) p_desc); }
};

extern cObjectFactory* pRegisterSpinner;

#endif // SPINNER_H
