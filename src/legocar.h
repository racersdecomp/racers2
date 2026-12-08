#ifndef LEGOCAR_H
#define LEGOCAR_H

#include "gmglobals.h"
#include "car.h"
#include "legowheel.h"
#include "factoryrefs.h"
#include "impactsounds.h"
#include "random.h"
#include "model.h"
#include "soundmanager.h"
#include "unk679e34.h"
#include "aisupervisor.h"
#include "eventnames.h"
#include "terrain.h"
#include "legobrick.h"

// Unit 0x440610 - 0x445bd0: cLegoCar (factory name "cLegoCar"), a cCar (car.h) with four wheel
// objects and a sub-object; the static wheel model names; and the car shell manager.

// Description of a cLegoCar: sCarDesc plus a parameter block pointer and an int.
class sLegoCarParams;
struct sLegoCarDesc : public sCarDesc {
	sLegoCarParams* m_unk0x104; // 0x104
	int m_unk0x108;   // 0x108
};

// VTABLE: LEGORACERS2 0x5315a4
class cRegisterLegoCar : public cObjectFactory {
public:
	cRegisterLegoCar(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// Parameter block of a car type, pointed to by the description (0x104): a polymorphic object
// (vtable at 0). Only slots 0x54 and 0x58 (position and rotation of the car) are used here.
class sLegoCarParams {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c(String24* p_name, int p_value);
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual Vector* VTable0x54();
	virtual Quaternion* VTable0x58();

	// The block is the driver, a cLegoRacer (aisupervisor.h); 0x447c60 is cLegoNormalRacer's (unk447190.h, inline in legocar.cpp).
	void ProcessNormalRacerCamera(int p_a, int p_b, float p_c, float p_d)
	{
		((cLegoRacer*) this)->ProcessNormalRacerCamera((cCamera*) p_a, (int*) p_b, p_c, p_d);
	}
	int CanHaveShield() { return ((cLegoRacer*) this)->CanHaveShield(); }
	void TriggerShield(float p_a) { ((cLegoRacer*) this)->TriggerShield(p_a); }
	unsigned int* GetControlData(int p_a) { return (unsigned int*) ((cLegoRacer*) this)->GetControlData(p_a); } // controller input
	void DoWheelie(float p_time);

	char m_unk0x04[0x58 - 0x04];
	int m_unk0x58;         // 0x58 car index
	char m_unk0x5c[0x70 - 0x5c];
	float m_unk0x70;       // 0x70 (cLegoRacer::m_unk0x70 read as a float)
	char m_unk0x74[0x110 - 0x74];
	float m_unk0x110;      // 0x110
	char m_unk0x114[0x130 - 0x114];
	Vector m_unk0x130;      // 0x130
	Quaternion m_unk0x13c;      // 0x13c
	// The tail of the driver object (cLegoRacer is 0x1f4 bytes; typeaudit BEYOND row, ta2). legocar.cpp
	// still reads these two through FUN_inline_At.
	char m_unk0x14c[0x1b0 - 0x14c];
	float m_unk0x1b0;      // 0x1b0 shield animator value
	char m_unk0x1b4[0x1ec - 0x1b4];
	int m_unk0x1ec;                      // 0x1ec engine voice playing flag
	class cLegoEngineSound* m_unk0x1f0;  // 0x1f0 engine sound
};

// A wheel (cLegoWheel, legowheel.h): a cWheel of 0x2c8 bytes, constructor 0x44b2f0.

// Contact record passed to the body's slot 13 (0x34): the two bodies involved.
struct sLegoCarContact {
	char m_unk0x00[0x0c];  // 0x00
	Vector m_normal;        // 0x0c
	char m_unk0x18[0x28 - 0x18]; // 0x18
	cMobilePhysics* m_a;      // 0x28
	cMobilePhysics* m_b;      // 0x2c
	Vector m_unk0x30;       // 0x30 relative velocity
};

// Field at a byte offset (the layouts of the parameter blocks are not worked out).
template <class T> inline T& FUN_inline_At(void* p_base, int p_offset)
{
	return *(T*) ((char*) p_base + p_offset);
}

// A virtual object at 0x5544b4 (bonusgame.h cBonusGameManager; slot 0x74 returns a float), viewed here.
class cUnk0x5544b4 {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70(float p_speed);
	virtual float VTable0x74();
};
class cBonusGameManager;
inline cUnk0x5544b4* FUN_inline_CarGame() { return (cUnk0x5544b4*) g_unk0x5544b4; }
struct cRaceManager;
extern char g_unk0x553888[];
// gpRaceData (terrain.h sGameState) is read as the car type table (0x344-byte entries).
extern float g_unk0x579118;
extern float g_unk0x5790cc;

// Object at *(gpRaceData + 0x48): ground probe cUnk0x4c4200 (terrain.h).

// Sub-object at sLegoCarParams + 0xf8 (unk44ca50.h).
typedef sUnk0x44cb90 cUnk0x44cb90;

// The engine sound object of a car type (sLegoCarParams + 0x1f0); provisional.
class cLegoEngineSound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c(float p_a);
	virtual void VTable0x30(float p_a);
	virtual void VTable0x34(float p_a);
	virtual void VTable0x38(float p_a, float p_b);
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
};
extern unsigned int g_unk0x549bb8; // frame counter

// Name strings in the table at 0x576f50: eventnames.h.

class cLegoCar;

// A brick object handed to the shell manager: a cLegoCarBrick (legobrick.h).
typedef cLegoCarBrick cLegoShellBrick;

// Collision shell of a car, built from the parts of a car (m_unk0x29c of cLegoCar, allocated
// with 0x34 bytes by the car's slot 4). The name is the one in the assertion strings.
// SIZE 0x34
class cCarShellManager {
public:
	cCarShellManager(); // 0x4451b0, out of line
	~cCarShellManager(); // 0x4451d0, out of line (a tail jump to FatalIfInitialised)

	void FatalIfInitialised();
	void ShutDownObject();
	void FUN_00445240(cLegoShellBrick** p_bricks, int p_count);
	void FatalIfShutdown();
	void FUN_004452f0(cLegoCar* p_car);
	void DeleteBricks();
	void DetachBrick(int p_index);
	void AttachBrick(int p_index, cLegoShellBrick* p_brick);
	void SetShellSize();

	int m_count;           // 0x00 number of entries in m_items
	int* m_items;          // 0x04
	int m_unk0x08;         // 0x08
	int m_unk0x0c;         // 0x0c
	int m_unk0x10;         // 0x10
	cUnk0x4fa8f0* m_unk0x14; // 0x14
	Vector m_unk0x18;       // 0x18
	Vector m_unk0x24;       // 0x24
	float m_unk0x30;       // 0x30
};

// 0x443360 (816 bytes, static-initialiser heavy like 0x4409a0; its calling convention is not known).
cObject* FUN_00443360(sLegoCarParams* p_params, const char* p_name, Vector* p_pos);

// SIZE 0x2d0
// VTABLE: LEGORACERS2 0x531604 cObject
// VTABLE: LEGORACERS2 0x5315b4 cMobilePhysics
class cLegoCar : public cCar {
public:
	cLegoCar(sLegoCarDesc* p_desc); // 0x4408a0, out of line

	void InitialiseObject(); // slot 4: 0x4409a0
	int UpdateObject(float p_time); // VTable0x18: slot 6: 0x442730
	int VTable0x24(); // slot 9: 0x442f20 (STUB, 628 bytes)
	void SendThatCarToTheFudgeFactory();  // STUB, 1456 bytes
	void ProcessSounds();  // STUB, 943 bytes
	void FXSmoke(); // PS2 name (no PC body; return type not attested)
	void SetFeedback(float p_a); // 0x445640
	// cMobilePhysics-only slots (vtable 0x5315b4): `this` is the body at +0x58, adjusted inside.
	virtual void CollisionEffectCallBack(int p_a);            // slot 4: 0x445990, contact response
	virtual int VTable0x34(sContact* p_contact); // slot 13: 0x444d30
	virtual void Body0x3c(int p_a, int p_b);     // slot 15: 0x444a00, collision callback
	virtual void VTable0x4c();                   // slot 19: 0x4449a0
	void DamageChassis(float p_value);   // 0x4449e0
	int VTable0x50(); // 0x440950

	void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // slot 1: 0x4436e0
	void ShutDownObject(); // slot 7: 0x4425a0
	int VTable0x20(); // slot 8: 0x4431a0
	void ProcessMessage(const String24* p_name, void* p_data); // slot 15: 0x4439f0 (cObject's event slot)
	void ManageTextureAnimation(int p_a, cRenderObject* p_model);
	void PutWheelsBackOn(); // slot 0x34 of the object at 0x284 (original 0x4447d0)
	void PlayDetatchBrickSound(); // slot 0x34 of the object at 0x288 (original 0x4447e0)
	void SpeedBoost(float p_a);
	void GetBackWheelPos(Vector* p_out);
	void GetBackWheelOffset(Vector* p_out);
	void CalcWheeliePosOffset(Vector* p_out, Quaternion* p_rot);
	int SpecialCameraControl(int p_a, int p_b); // VTable0x44: slot 17: 0x443c00
	void DisableCar();
	void EnableCar();
	void SndCalcBestWheelSpeed();
	void SndCalcBestWheelSlip();
	void StopSounds();
	float GetSurfaceGrip();
	void FUN_00444530(float p_a);
	void RepairTheCarTotally();
	void NotifyPitFix(float p_a);
	void RepairChassis(float p_a);
	void FixCar(float p_a);
	void DamageCar(float p_a);
	void PinkEffectRepair();

	char m_unk0x1b8[4];       // 0x1b8
	sLegoCarParams* m_unk0x1bc; // 0x1bc parameter block from the description
	cLegoWheel* m_wheels[4];  // 0x1c0
	int* m_unk0x1d0;          // 0x1d0
	float* m_unk0x1d4;        // 0x1d4
	char m_unk0x1d8[0x1f4 - 0x1d8];
	float m_unk0x1f4;         // 0x1f4 (0x447bb0 adds to it and clamps at 1)
	char m_unk0x1f8[0x204 - 0x1f8];
	int m_unk0x204;           // 0x204
	Vector m_unk0x208;         // 0x208
	unsigned int m_unk0x214;  // 0x214
	int m_unk0x218;           // 0x218
	float m_unk0x21c;         // 0x21c
	char m_unk0x220[0x228 - 0x220];
	int m_unk0x228;           // 0x228
	char m_unk0x22c[0x240 - 0x22c];
	float m_unk0x240;         // 0x240
	float m_unk0x244;         // 0x244
	int m_unk0x248;           // 0x248
	void* m_unk0x24c[4];      // 0x24c
	float m_unk0x25c;         // 0x25c
	float m_unk0x260;         // 0x260
	int m_unk0x264;           // 0x264
	int m_unk0x268;           // 0x268
	cSoundVoice* m_voices[9]; // 0x26c
	int m_unk0x290;           // 0x290
	int m_unk0x294;           // 0x294
	cCarBrickManager* m_unk0x298; // 0x298
	cCarShellManager* m_unk0x29c; // 0x29c
	float m_unk0x2a0;         // 0x2a0
	float m_unk0x2a4;         // 0x2a4
	float m_unk0x2a8;         // 0x2a8
	float m_unk0x2ac;         // 0x2ac
	float m_unk0x2b0;         // 0x2b0
	float m_unk0x2b4;         // 0x2b4
	float m_unk0x2b8;         // 0x2b8
	float m_unk0x2bc;         // 0x2bc
	float m_unk0x2c0;         // 0x2c0
	int m_unk0x2c4;           // 0x2c4
	int m_unk0x2c8;           // 0x2c8
	int m_unk0x2cc;           // 0x2cc
};

// FUNCTION: LEGORACERS2 0x440830
inline cObject* cRegisterLegoCar::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	sLegoCarDesc* desc = (sLegoCarDesc*) p_desc;
	*(Vector*) &((sGeneralMobileDesc*) desc)->m_unk0x60 = FUN_inline_Vec3(0.44036695f, 0.35294116f, 1.0666666f);
	desc->m_unk0xf0.m_unk0xf8 = 0.5f;
	return new cLegoCar(desc);
}

#endif // LEGOCAR_H
