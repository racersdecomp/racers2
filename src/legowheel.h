#ifndef LEGOWHEEL_H
#define LEGOWHEEL_H

#include "wheel.h"

// Unit 0x44b260 - 0x44ca50: cLegoWheel, the wheel object of a cLegoCar (the car creates four of them,
// 0x2c8 bytes each). It is a cWheel (wheel.h; constructor 0x4cc820) that overrides the update and the
// contact handling: the update (0x44b3d0) is the cWheel one plus the road-surface lookup and the
// skid / dust effects. The parent object (m_parent) is the cLegoCar. Vtables 0x531a88 (cObject),
// 0x531a38 (cMobilePhysics) and 0x531a34 (the 0x18c constraint part, slot 0 = the shared destructor
// thunk 0x44ca40). Its static data: 2 pi (0x56ec98, maths.h), a name (0x56eca0) and the two
// reciprocal floats 0x56ec90 / 0x56ec94.

class cLegoCar;
class cBGRA;
class cLegoRacer;

// The skid-mark / dust trail state of one wheel (0x18 bytes, at +0x2b0): two handles into the effects
// manager's trail lists (-1 = none) and the tuning values.
// SIZE 0x18
struct cLegoTyreMarks {
	cLegoTyreMarks(float p_a, float p_b, float p_c, float p_d); // 0x44c2d0
	float CalculateIntensity(float p_speed);                        // speed -> 0..1 fade
	void AddSkidding(const Vector& p_pos, const Vector& p_dir, const cBGRA& p_colour, float p_speed); // skid mark (PS2 signature)
	void StopSkidding();                                       // end the skid mark
	void StopIceCracks();                                       // end the dust trail
	void AddIceCracks(const Vector& p_pos, const Vector& p_dir); // dust trail (PS2 signature)

	int m_unk0x00;     // 0x00 skid mark handle
	int m_unk0x04;     // 0x04 dust trail handle
	float m_unk0x08;   // 0x08
	float m_unk0x0c;   // 0x0c
	float m_unk0x10;   // 0x10 lower speed
	float m_unk0x14;   // 0x14 upper speed
};

// The spark spawner at 0x5430f8 (minifig.h calls it as cUnk0x5430f8): here the arguments are the
// point, the strength and an 8-byte colour (the four colour bytes and the surface's amount).

// SIZE 0x2c8
// VTABLE: LEGORACERS2 0x531a88 cObject
// VTABLE: LEGORACERS2 0x531a38 cMobilePhysics
// VTABLE: LEGORACERS2 0x531a34
class cLegoWheel : public cWheel {
public:
	cLegoWheel(sObjectDesc* p_desc); // 0x44b2f0, out of line

	virtual void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot);  // slot 1: 0x44bde0
	virtual void InitialiseObject();                      // slot 4: 0x44bdc0
	virtual int UpdatePhysics();                         // slot 8: 0x44b3d0 (+ thunk 0x44ca10 for cMobilePhysics slot 0x2c)
	virtual int PreparePhysics();                         // slot 9: 0x44c050 (+ thunk 0x44ca20 for slot 0x30)
	virtual void ProcessMessage(const String24& p_name, void* p_data); // slot 15: 0x44c100
	// FUNCTION: LEGORACERS2 0x44b350
	virtual int GetObjectSize() { return sizeof(*this); } // slot 20
	virtual void CollisionEffectCallBack(sContact* p_contact_arg);       // cMobilePhysics slot 0x10: 0x44c630 (dust when a wheel hits)
	virtual int PreventCollisionImpulse(sContact* p_contact);      // cMobilePhysics slot 0x34: 0x44c040
	virtual void StoreSpecialContact(sContact* p_contact);           // VTable0x38: cMobilePhysics slot 0x38: 0x44bf50

	void MoveTheWheel(float p_compression, float p_torque); // rolling / suspension position

	// Parts of the update (0x44b3d0), inline members defined in legowheel.cpp. No PS2 names (MW inlined them);
	// they reproduce the original's inline budget (whl1: the colour ctor of the surface record is cut there).
	inline void FUN_inline_ScaleContact(cMaterialPoint* own);
	inline void FUN_inline_ApplyWheelForce(cLegoCar* car, const Vector& force, const Vector& side);
	inline void FUN_inline_TyreMarks(cLegoCar* car, Vector& groundPoint, Vector* normal, int front);
	inline void FUN_inline_FlameTrails(cLegoCar* car, cLegoRacer* params, Vector& groundPoint, int front);

	Vector& FUN_inline_Vec0xd4() { return *(Vector*) ((char*) this + 0xd4); }

	Vector m_unk0x294;      // 0x294
	Vector m_unk0x2a0;      // 0x2a0
	int m_unk0x2ac;        // 0x2ac frames left of the "special surface" state
	cLegoTyreMarks m_unk0x2b0; // 0x2b0
};

#endif // LEGOWHEEL_H
