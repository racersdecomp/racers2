#ifndef LEGOCAR_H
#define LEGOCAR_H

#include "gamemanager.h"
#include "car.h"
#include "model.h"
#include "soundmanager.h"
#include "aisupervisor.h"
#include "legobrick.h"

class cLegoWheel;

struct cCollisionInfo;
class cPhysicsCollInfo;

// Unit 0x440610 - 0x445bd0: cLegoCar (factory name "cLegoCar"), a cCar (car.h) with four wheel
// objects and a sub-object; the static wheel model names; and the car shell manager.

// Description of a cLegoCar (PS2 sInitLegoCar, D5 of initdesc_hierarchy_1215): sInitCar plus the driver and an int.
// PS2 cLegoCar(sInitLegoCar*) passes the pointer unchanged to cCar(sInitCar*) -> sInitLegoCar starts with sInitCar.
// The constructor / empty destructor are CreateALegoCar's function-local static's (0x443360; op165: was legocar.cpp's
// sLcFullDesc twin with an sInitCar-shaped member head). The factory size is 0x110.
class cLegoRacer;
struct scHandling; // legocar.cpp
// SIZE 0x110
struct sInitLegoCar : public sInitCar {
	sInitLegoCar(const sInitCar& p_car, cLegoRacer* p_driver, int p_bricks, scHandling* p_handling)
		: sInitCar(p_car), m_unk0x104(p_driver), m_unk0x108(p_bricks), m_unk0x10c(p_handling)
	{
	}
	~sInitLegoCar() {}

	cLegoRacer* m_unk0x104;  // 0x104 the driver
	int m_unk0x108;          // 0x108 the car's brick set (gpRaceData racer entry m_bricks; cLegoCar::m_unk0x294)
	scHandling* m_unk0x10c;  // 0x10c
};

// VTABLE: LEGORACERS2 0x5315a4
class cRegisterLegoCar : public cObjectFactory {
public:
	cRegisterLegoCar(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

// The car's driver (description 0x104, cLegoCar::m_unk0x1bc) is aisupervisor.h cLegoRacer (PS2 CreateALegoCar(cLegoRacer*, ...)).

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
inline cUnk0x5544b4* FUN_inline_CarGame() { return (cUnk0x5544b4*) gTheGameManager.m_pBonusGameManager; }
struct cRaceManager;

// Sub-object at cLegoRacer + 0xf8 (unk44ca50.h).
typedef sUnk0x44cb90 cUnk0x44cb90;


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

	void FatalIfInitialised() const;
	void ShutDownObject();
	void FUN_00445240(cLegoShellBrick** p_bricks, int p_count); // PS2? cAtomPhysics::cAtomPhysics
	void FatalIfShutdown();
	void InitialiseObject(cLegoCar* p_car);
	void DeleteBricks();
	void DetachBrick(int p_index);
	void AttachBrick(int p_index, cLegoShellBrick* p_brick);
	void SetShellSize();

	int m_count;           // 0x00 number of entries in m_items
	cCollisionObject** m_items; // 0x04
	cCollisionObject* m_unk0x08; // 0x08
	cCollisionShell* m_unk0x0c; // 0x0c
	cCollisionObject* m_unk0x10; // 0x10
	cUnk0x4fa8f0* m_unk0x14; // 0x14
	Vector m_unk0x18;       // 0x18
	Vector m_unk0x24;       // 0x24
	float m_unk0x30;       // 0x30
	void SetBricks(cLegoCarBrick**, int); // PS2 (no PC body; return type assumed)
};

// 0x443360 (816 bytes, static-initialiser heavy like 0x4409a0; its calling convention is not known).

// SIZE 0x2d0
// VTABLE: LEGORACERS2 0x531604 cObject
// VTABLE: LEGORACERS2 0x5315b4 cMobilePhysics
class cLegoCar : public cCar {
public:
	// The engine sound set (m_unk0x228), chosen from the wheel type at creation; the names follow the looped engine
	// samples each value loads in CreateSounds (op137). No PS2 enum: UNSURE-NAME.
	enum eEngineSound {
		eEngineTwoStroke = 0,   // 2strrev / 2stidle
		eEngineSmallDiesel = 1, // smaldrev / smaldidl
		eEngineBigDiesel = 2,   // bigdrev / bigdidle (also the default)
		eEnginePetrol1 = 3,     // revpet1 / idlepet2
		eEnginePetrol2 = 4,     // revpet2 / idlepet2
		eEngineUfo = 5,         // mars ufo02 / blueeng
		eEngineLandYacht = 6    // landyat / gravel
	};
	static cObject* CreateALegoCar(cLegoRacer* p_params, char* p_name, const Vector& p_pos); // 0x443360 (PS2 cLegoCar::CreateALegoCar)
	static const float m_CloseCamDist; // PS2 cLegoCar::m_CloseCamDist (0x531590)
	static const float m_TurboCamDist; // PS2 cLegoCar::m_TurboCamDist (0x531594)
	static const float m_cMaxPitTimer; // PS2 cLegoCar::m_cMaxPitTimer (0x531598)
	static const float m_cMaxPitHumVol; // PS2 cLegoCar::m_cMaxPitHumVol (0x53159c)
	static const float m_MinCollisionVelThreshold; // PS2 cLegoCar::m_MinCollisionVelThreshold (0x5315a0)
	cLegoCar(sInitLegoCar* p_desc); // 0x4408a0, out of line
	~cLegoCar(); // 0x440980, out of line (PS2 cLegoCar::~cLegoCar is global in Lego Car.cpp)

	void InitialiseObject(); // slot 4: 0x4409a0
	int UpdateObject(float p_time); // VTable0x18: slot 6: 0x442730
	int PreparePhysics(); // slot 9: 0x442f20 (STUB, 628 bytes)
	void SendThatCarToTheFudgeFactory();  // STUB, 1456 bytes
	void ProcessSounds();  // STUB, 943 bytes
	void FXSmoke(); // empty on PC (legocar.cpp; folded into the shared ret 0x479030)
	void SetFeedback(float p_a); // 0x445640
	// cMobilePhysics-only slots (vtable 0x5315b4): `this` is the body at +0x58, adjusted inside.
	virtual void CollisionEffectCallBack(cCollisionInfo* p_a);            // slot 4: 0x445990, contact response
	virtual int PreventCollisionImpulse(cCollisionInfo* p_contact); // slot 13: 0x444d30
	virtual void CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys);     // slot 15: 0x444a00, collision callback
	virtual void ZeroKineticEnergy();                   // slot 19: 0x4449a0
	void RequestKillMotion(float p_value);   // 0x4449e0
	int GetObjectSize(); // 0x440950

	void StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot); // slot 1: 0x4436e0
	void ShutDownObject(); // slot 7: 0x4425a0
	int UpdatePhysics(); // slot 8: 0x4431a0
	void ProcessMessage(String24& p_name, void* p_data); // slot 15: 0x4439f0 (cObject's event slot)
	void ManageTextureAnimation(int p_a, cRenderObject* p_model);
	void PutWheelsBackOn(); // slot 0x34 of the object at 0x284 (original 0x4447d0)
	void PlayDetatchBrickSound(); // slot 0x34 of the object at 0x288 (original 0x4447e0)
	void SpeedBoost(float p_a);
	void GetBackWheelPos(Vector* p_out);
	void GetBackWheelOffset(Vector* p_out);
	void CalcWheeliePosOffset(Vector& p_out, Quaternion& p_rot);
	int SpecialCameraControl(cCamera* p_camera, int& p_result); // VTable0x44: slot 17: 0x443c00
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
	cLegoRacer* m_unk0x1bc; // 0x1bc parameter block from the description
	cLegoWheel* m_wheels[4];  // 0x1c0
	sCarBuilderEntry* m_unk0x1d0; // 0x1d0 the chassis entry of WheelData
	sSurface* m_unk0x1d4;     // 0x1d4 the racer's surface record (&m_unk0x1bc->m_unk0xe4, set by InitialiseObject)
	int m_unk0x1d8;           // 0x1d8 wheels touching the ground (0x443cd0)
	int m_unk0x1dc;           // 0x1dc upright state: -1 unset, 0 recovering, 1 upright (0x443cd0)
	int m_unk0x1e0;           // 0x1e0 frames in the current upright state
	Quaternion m_unk0x1e4;    // 0x1e4 rotation saved by the upright recovery
	float m_unk0x1f4;         // 0x1f4 (0x447bb0 adds to it and clamps at 1)
	Vector m_unk0x1f8;        // 0x1f8 velocity saved by the upright recovery
	int m_unk0x204;           // 0x204
	Vector m_unk0x208;         // 0x208
	unsigned int m_unk0x214;  // 0x214
	float m_unk0x218;         // 0x218 twice the driver's 0x7c
	float m_unk0x21c;         // 0x21c the driver's 0x74
	float m_unk0x220;         // 0x220 the driver's 0x78
	float m_unk0x224;         // 0x224 engine time (0.3 at init, counts up to 5)
	int m_unk0x228;           // 0x228 eEngineSound
	float m_unk0x22c;         // 0x22c collision sound hold-off (0.2 s)
	float m_unk0x230;         // 0x230 collision strength
	Vector m_unk0x234;        // 0x234 collision normal
	float m_unk0x240;         // 0x240
	float m_unk0x244;         // 0x244
	int m_unk0x248;           // 0x248
	void* m_unk0x24c[4];      // 0x24c
	float m_unk0x25c;         // 0x25c
	float m_unk0x260;         // 0x260
	float m_unk0x264;         // 0x264 engine sound fade
	float m_unk0x268;         // 0x268 boost sound level (0 - 1)
	cSoundVoice* m_voices[9]; // 0x26c
	unsigned int m_unk0x290;  // 0x290 frame of the last collision sound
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
	float m_unk0x2c4;         // 0x2c4 impact this frame, mass-weighted (0x445990)
	float m_unk0x2c8;         // 0x2c8 impact this frame
	int m_unk0x2cc;           // 0x2cc impact sound id (0x445990)
	void PlayAttatchBrickSound(); // PS2 (no PC body; return type assumed)
	void RemoveTheWheels(); // PS2 (no PC body; return type assumed)
};

// FUNCTION: LEGORACERS2 0x440830
inline cObject* cRegisterLegoCar::MakeGameObj(int p_unused, void* p_desc)
{
	sInitLegoCar* desc = (sInitLegoCar*) p_desc;
	desc->m_body.m_unitInvIBody = MatDiag(0.44036695f, 0.35294116f, 1.0666666f);
	desc->m_unk0xf0.m_unk0xf8 = 0.5f;
	return new cLegoCar(desc);
}

extern sFileName gLegoWheelModelFileNames[14];

#endif // LEGOCAR_H
