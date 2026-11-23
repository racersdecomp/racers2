#ifndef UNK447190_H
#define UNK447190_H

#include "objectlist.h"
#include "bonuspickup.h"
#include "camerarig.h"
#include "light.h"
#include "aisupervisor.h"
#include "legocar.h"
#include "minifig.h"

// Unit 0x447190 - 0x4483b0: an AI-controlled object (the string "cBonusAIObject" / "cCarAIObject"
// are the names it gives its car). All class names here are guesses.

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
inline Quaternion FUN_inline_Quat(float p_x, float p_y, float p_z, float p_w)
{
	Quaternion q;
	q.m_x = p_x;
	q.m_y = p_y;
	q.m_z = p_z;
	q.m_w = p_w;
	return q;
}
#endif

// The body sub-object at +0x58 of a mobile object (see cMobilePhysics in generalmobile.h).
class cUnk0x58Body {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual Vector* VTable0x14();      // position
	virtual Matrix* VTable0x18();  // rotation matrix
	virtual Quaternion* VTable0x1c();      // rotation
	virtual void VTable0x20(Vector* p_a);
	virtual void VTable0x24(Quaternion* p_a);
};

// The car (+0x1f8): a cLegoCar (legocar.h) viewed with its body at +0x58; the methods forward to cLegoCar's.
class cUnk0x1f8Obj : public cObject {
public:
	virtual int VTable0x50();
	virtual void VTable0x54(float p_a);

	cUnk0x58Body* FUN_inline_Body() { return (cUnk0x58Body*) ((char*) this + 0x58); }

	cLegoCar* FUN_inline_Car() { return (cLegoCar*) this; }
	void SpeedBoost(float p_a) { FUN_inline_Car()->SpeedBoost(p_a); }
	void CalcWheeliePosOffset(Vector* p_a, Quaternion* p_b) { FUN_inline_Car()->CalcWheeliePosOffset(p_a, p_b); }
	void DisableCar() { FUN_inline_Car()->DisableCar(); }
	void EnableCar() { FUN_inline_Car()->EnableCar(); }
	void FUN_00444580(float p_a) { FUN_inline_Car()->FUN_00444580(p_a); }
	void RepairTheCarTotally() { FUN_inline_Car()->RepairTheCarTotally(); }
	void NotifyPitFix(float p_a) { FUN_inline_Car()->NotifyPitFix(p_a); }
	// Sets or clears the m_unk0x1ac flag bits p_mask.
	void SetFlag(unsigned int p_mask, int p_on)
	{
		if (p_on) {
			m_unk0x1ac |= p_mask;
		}
		else {
			m_unk0x1ac &= ~p_mask;
		}
	}

	char m_unk0x58[0x1ac - 0x58]; // 0x58
	unsigned int m_unk0x1ac;      // 0x1ac
	char m_unk0x1b0[0x1f4 - 0x1b0]; // 0x1b0
	float m_unk0x1f4;             // 0x1f4
	char m_unk0x1f8[0x208 - 0x1f8]; // 0x1f8
	Vector m_unk0x208;             // 0x208
};

// The object at +0x1f4: a cLegoMiniFig (minifig.h) viewed; the methods forward to it.
class cUnk0x1f4Obj : public cObject {
public:
	cLegoMiniFig* FUN_inline_Fig() { return (cLegoMiniFig*) this; }
	void PickHead(int p_a) { FUN_inline_Fig()->PickHead(p_a); }
	void PickTorso(int p_a, int p_b) { FUN_inline_Fig()->PickTorso(p_a, p_b); }
	void PickLegs(int p_a) { FUN_inline_Fig()->PickLegs(p_a); }
	void PickExpression(int p_a) { FUN_inline_Fig()->PickExpression(p_a); }
	void PickFace(int p_a) { FUN_inline_Fig()->PickFace(p_a); }
	void SetNextBuilderAnim(const char* p_name, float p_a, int p_b) { FUN_inline_Fig()->SetNextBuilderAnim(p_name, p_a, p_b); }
	void ChangeMiniFigMode(int p_a) { FUN_inline_Fig()->ChangeMiniFigMode(p_a); }
	void ForceMinifigPosition(Vector* p_a) { FUN_inline_Fig()->ForceMinifigPosition(p_a); }

	char m_unk0x58[0x64 - 0x58]; // 0x58
	void* m_unk0x64;             // 0x64
};

// Object whose +0x180 holds a pointer to the car.
struct sUnk0xa8 {
	char m_unk0x00[0x180];
	cObject* m_unk0x180; // 0x180
};

// The base class is cLegoRacer (aisupervisor.h, constructor 0x4484b0, 0x1f4 bytes).

struct sUnk0x490130 {
	char m_unk0x00[0x180];
	int m_unk0x180; // 0x180
};

// Game object holder behind 0x5544a4: cUnk0x5544a4 (bonuspickup.h).

// The light data at +0x58 of the +0x204 object: cLightData (light.h).
typedef cLightData cUnk0x4bed30;

// The object at +0x204 (a cObject with a helper at +0x58).
class cUnk0x204Obj : public cObject {
public:
	cUnk0x4bed30* FUN_inline_Sub() { return (cUnk0x4bed30*) ((char*) this + 0x58); }
};

// SIZE 0x208
// VTABLE: LEGORACERS2 0x53180c
class cLegoNormalRacer : public cLegoRacer {
public:
	cLegoNormalRacer(sObjectDesc* p_desc);

	virtual void InitialiseObject();
	virtual int VTable0x50();
	virtual void ShutDownObject();
	virtual int VTable0x18(float p_time);
	virtual void VTable0x5c(Vector* p_a, int p_b);  // 0x447a40
	virtual void VTable0x60(Quaternion* p_a, int p_b);  // 0x447ac0
	virtual void VTable0x64();                     // 0x447b90
	virtual void VTable0x68(float p_a);            // 0x447c10
	virtual void VTable0x6c(float p_a);            // 0x447bb0
	virtual void VTable0x70();                     // 0x447920
	virtual void VTable0x74(int p_a);              // 0x447b20
	virtual void VTable0x78();                     // 0x447b70
	virtual void VTable0x7c(int p_flag) { SetIgnoreControllerInputs(p_flag); } // 0x446630 (same code as cLegoMechRacer's)
	virtual void VTable0x80(int p_a, float p_b, int* p_c); // 0x447e50

	void SetModeOnFoot();
	void SetModeDriving();
	void SetModeStanding();
	void FUN_00447c50(float p_a);
	void FUN_00447c60(float p_a);
	void UpdateWheelie(float p_a);
	void SetWeaponFiredTimer();

	cUnk0x1f4Obj* m_unk0x1f4; // 0x1f4
	cUnk0x1f8Obj* m_unk0x1f8; // 0x1f8
	float m_unk0x1fc; // 0x1fc
	float m_unk0x200; // 0x200
	cUnk0x204Obj* m_unk0x204; // 0x204
};

#endif // UNK447190_H
