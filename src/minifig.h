#ifndef MINIFIG_H
#define MINIFIG_H

#include "gamemanager.h"
#include "objectlist.h"
#include "skelmobile.h"
#include "aisupervisor.h"
#include "bgra.h"

// Character database (gTheGameManager.m_pBodypartManager, a cGameManager member, gamemanager.h): chardb.h.

// Description of a cLegoMiniFig (PS2 sInitLegoMiniFig, Minifigs.cpp): an sInitCObject head (cObjectControl(1, 0, ...))
// followed by the figure's owner, start mode and body parts.
// SIZE 0x64
struct sInitLegoMiniFig : public sInitCObject {
	sInitLegoMiniFig(cLegoRacer* p_a, int p_b, int p_c, int p_d, int p_e, const String24& p_name);

	cLegoRacer* m_racer;        // 0x34 the car the figure drives, or 0. UNSURE-NAME
	int m_mode;                 // 0x38 start mode (eMiniFigMode). UNSURE-NAME
	int m_headID;               // 0x3c UNSURE-NAME
	int m_faceID;               // 0x40 -1 alien, -2 rama. UNSURE-NAME
	int m_torsoID;              // 0x44 UNSURE-NAME
	int m_legsID;               // 0x48 UNSURE-NAME
	String24 m_skeletonName;    // 0x4c name given to the body's skeleton. UNSURE-NAME
};


class cLegoMiniFig;

// Contact record passed to a collision effect callback.
struct sMiniFigContact {
	Vector m_relPos;                // 0x00 contact point relative to m_mobileA. UNSURE-NAME
	Vector m_unk0x0c;               // 0x0c
	char m_unk0x18[0x28 - 0x18];    // 0x18
	cMobilePhysics* m_mobileA;      // 0x28 UNSURE-NAME
	cMobilePhysics* m_mobileB;      // 0x2c UNSURE-NAME
	Vector m_impact;                // 0x30 its length is the strength of the hit. UNSURE-NAME
};

// PS2 cLegoCollisionEffects (gLegoCollisionEffects, Minifigs.cpp): the sparks made by collisions. Not polymorphic: the
// cAtomPhysics is a member at offset 0, not a base.
class cLegoCollisionEffects {
public:
	void SpawnSparks(const Vector* p_pos, float p_strength, cBGRA p_colour, float p_scale); // 0x4403f0. UNSURE-NAME

	cAtomPhysics m_unk0x00; // 0x00 UNSURE-NAME: never read on PC
};

extern cLegoCollisionEffects* gpLegoCollisionEffects;

// The body of a character: a cWalkerSkeleton plus the figure that owns it. The head is a cGeneralMobileFadable, which
// cLegoMiniFig also holds as a cLegoSkeleton (provisional).
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531b90 cObject
// VTABLE: LEGORACERS2 0x531b40 cMobilePhysics
class cLegoSkeleton : public cWalkerSkeleton {
public:
	void SetRenderCamera(cCamera* p_camera) // render in this camera only. UNSURE-NAME
	{
		m_pRenderCam = p_camera;
		m_renderInAllCameras = 0;
	}
	cLegoSkeleton(sInitSkeleton& p_desc); // 0x44ec20

	virtual int UpdatePhysics();                         // 0x4518d0 (and 0x451a80, the thunk for the body's slot)
	virtual void ProcessMessage(String24& p_name, void* p_value); // 0x451960 (cObject slot 15)
	// FUNCTION: LEGORACERS2 0x445ee0 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: 0x445ee0

	// Sparks, hit reactions and the foot contact point (0x451640).
	virtual void CollisionEffectCallBack(cCollisionInfo* p_contact);

	void UpdateForceFeedback(float p_speed); // spring / engine rumble on the driver's controller. UNSURE-NAME

	cLegoMiniFig* m_miniFig;               // 0x39c UNSURE-NAME
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void SetFeedback(float); // cLegoSkeleton::SetFeedback(float): absent from PS2 function list (declared in the PS2 class only; no body)
};

// Members of cLegoMiniFig that construct themselves to a zero vector and the identity rotation.
struct sMiniFigVec3 : public Vector {
	sMiniFigVec3()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
	sMiniFigVec3& operator=(const Vector& p_v)
	{
		Vector::operator=(p_v);
		return *this;
	}
};

struct sMiniFigQuat : public Quaternion {
	sMiniFigQuat()
	{
		Vector v = Vector(0.0f, 0.0f, 0.0f);
		Vector::operator=(v);
		m_w = 1.0f;
	}
	sMiniFigQuat& operator=(const Quaternion& p_q)
	{
		Quaternion::operator=(p_q);
		return *this;
	}
};

// UNSURE-NAME: cLegoMiniFig::m_state (ChangeMiniFigMode), named after the ModeInit* / Mode* function each value runs.
enum eMiniFigMode {
	tMiniFigModeDriving = 1,
	tMiniFigModeOnFoot = 2,
	tMiniFigModeBuilder = 3,
	tMiniFigModeCarBuilder = 4,
	tMiniFigModeNoAnimation = 5,
	tMiniFigModeStanding = 6
};

// UNSURE-NAME: cLegoMiniFig::m_runState (ModeOnFoot), named after the animation each step plays.
enum eMiniFigRunState {
	tMiniFigRunInAir = 1,  // "INAIR_LOOP" until the skeleton reaches the ground
	tMiniFigRunBlend = 2,  // blending into the run animations
	tMiniFigRunRunning = 3
};

// A LEGO character: body and head models, driving, walking or building.
// SIZE 0x198
// VTABLE: LEGORACERS2 0x531be4
class cLegoMiniFig : public cObject {
public:
	static const float m_FigRunSpeedDefault; // PS2 cLegoMiniFig::m_FigRunSpeedDefault (0x531b30)
	static const float m_FigRunSpeedHigh; // PS2 cLegoMiniFig::m_FigRunSpeedHigh (0x531b34)
	static const float m_FigRunSpeedHighest; // PS2 cLegoMiniFig::m_FigRunSpeedHighest (0x531b38)
	void ModeNoAnimation(float p_time); // PS2 name (no PC body; return type not attested)
	cLegoMiniFig(sInitLegoMiniFig& p_desc); // 0x44f450
	~cLegoMiniFig();                    // 0x44f560
	int UpdateObject(float p_time);   // VTable0x18: vtable+0x18 (0x44f250)
	void InitialiseObject();            // vtable+0x10 (0x44ec50)
	void ShutDownObject();            // vtable+0x1c (0x44f0d0)
	void SetupLegodudeFootsteps();
	void InitialiseShield();
	int SpecialCameraControl(cCamera* p_camera, int& p_result); // VTable0x44: vtable+0x44 (0x450e40)
	// FUNCTION: LEGORACERS2 0x44f530
	virtual int GetObjectSize() { return sizeof(*this); } // vtable+0x50

	void PickHead(int p_a);
	void PickTorso(int p_a, int p_b);
	void PickLegs(int p_a);
	void PickExpression(int p_a);
	void PickFace(int p_a);
	void SetNextBuilderAnim(char* p_name, float p_a, int p_b);
	void ChangeMiniFigMode(int p_state);
	void ForceMinifigPosition(const Vector& p_pos);
	void DoSeatPositionThing(Vector* p_pos);
	void PositionFigHead();
	void ModeInitDriving();
	void ModeDriving(float p_time);
	void ModeBuilder(float p_time);
	void ModeOnFoot(float p_time);
	void ModeInitBuilder();
	void ModeInitCarBuilder();
	void ModeInitOnFoot();
	void ModeInitStanding();
	void TellMiniFigAboutCarHit(Vector* p_vec);
	void ModeInitNoAnimation();
	void ModeStanding(float p_time);
	void MakeTheMiniFigLookSomewhereInteresting();
	void UpdateShield();
	void ModeCarBuilder(float p_time);
	void ShutdownShield();
	void ActivateShield(float p_duration); // UNSURE-NAME
	void ShutdownFootsteps();

	void TriggerShield(const cTextureBlend* p_a);
	void SetForcedMaterial(int p_material); // UNSURE-NAME
	void ResetForcedTexture();
	void ResetForcedMaterial();

	int m_state;                  // 0x58 eMiniFigMode
	cLegoRacer* m_racer;          // 0x5c UNSURE-NAME
	int m_unk0x60;                // 0x60
	cLegoSkeleton* m_body;        // 0x64 UNSURE-NAME
	cLegoSkeleton* m_head;        // 0x68 UNSURE-NAME
	cModel* m_originalHeadModel;  // 0x6c saved before PickHead swaps the model. UNSURE-NAME
	int m_descHeadID;             // 0x70 from the description; used when there is no racer. UNSURE-NAME
	int m_descFaceID;             // 0x74 UNSURE-NAME
	int m_descTorsoID;            // 0x78 UNSURE-NAME
	int m_descLegsID;             // 0x7c UNSURE-NAME
	int m_raceType;               // 0x80 tRaceHuman / tRaceAlien / tRaceRama. UNSURE-NAME
	int m_headID;                 // 0x84 UNSURE-NAME
	int m_torsoID;                // 0x88 UNSURE-NAME
	int m_legsID;                 // 0x8c UNSURE-NAME
	int m_faceID;                 // 0x90 UNSURE-NAME
	int m_unk0x94;                // 0x94
	int m_torsoTexture;           // 0x98 texture now on the model. UNSURE-NAME
	int m_legsTexture;            // 0x9c UNSURE-NAME
	int m_faceTexture;            // 0xa0 UNSURE-NAME
	String24 m_skeletonName;      // 0xa4 UNSURE-NAME
	sMiniFigVec3 m_startPos;      // 0xbc UNSURE-NAME
	sMiniFigQuat m_startRot;      // 0xc8 UNSURE-NAME
	int m_defaultBodyTexture;     // 0xd8 the model's own texture id, replaced by PickTorso. UNSURE-NAME
	int m_defaultFaceTexture;     // 0xdc UNSURE-NAME
	int m_defaultLegsTexture;     // 0xe0 UNSURE-NAME
	float m_steerBlend;           // 0xe4 driving lean, -1..1. UNSURE-NAME
	float m_crashBlend;           // 0xe8 crash reaction, -1 rear .. 1 front. UNSURE-NAME
	int m_unk0xec;                // 0xec
	int m_crashSlotAnim;          // 0xf0 animation in slot 2: 0 rear, 1 front, -1 none. UNSURE-NAME
	int m_steerSlotAnim;          // 0xf4 animation in slot 1: 0 left, 1 right, -1 none. UNSURE-NAME
	int m_crashFrontAnim;         // 0xf8 animation IDs. UNSURE-NAME
	int m_crashRearAnim;          // 0xfc UNSURE-NAME
	int m_driveLeftAnim;          // 0x100 UNSURE-NAME
	int m_driveRightAnim;         // 0x104 UNSURE-NAME
	float m_crashBlendStep;       // 0x108 added to m_crashBlend each frame of a hit. UNSURE-NAME
	float m_crashTime;            // 0x10c time the hit still pushes. UNSURE-NAME
	int m_runLeftAnim;            // 0x110 UNSURE-NAME
	int m_runRightAnim;           // 0x114 UNSURE-NAME
	int m_runLoopAnim;            // 0x118 UNSURE-NAME
	int m_runState;               // 0x11c eMiniFigRunState. UNSURE-NAME
	float m_runBlend;             // 0x120 blend into the run animations. UNSURE-NAME
	float m_runAmount;            // 0x124 0 standing .. 1 running, from the accelerate button. UNSURE-NAME
	float m_turnAmount;           // 0x128 -1..1, from steering. UNSURE-NAME
	float m_runAnimSpeed;         // 0x12c UNSURE-NAME
	char m_unk0x130[0x138 - 0x130]; // 0x130
	float m_builderAnimTime;      // 0x138 time since the builder animation changed. UNSURE-NAME
	float m_builderAnimEnd;       // 0x13c UNSURE-NAME
	char* m_queuedBuilderAnim;    // 0x140 played after the current cross-fade. UNSURE-NAME
	int m_builderAnimSlot;        // 0x144 slot for the next builder animation, 0 or 1. UNSURE-NAME
	int m_unk0x148;               // 0x148
	int m_expression;             // 0x14c UNSURE-NAME
	float m_expressionTime;       // 0x150 UNSURE-NAME
	float m_expressionDelay;      // 0x154 UNSURE-NAME
	char m_unk0x158[0x164 - 0x158]; // 0x158
	float m_lookTime;             // 0x164 UNSURE-NAME
	float m_lookDelay;            // 0x168 time until the next random head target. UNSURE-NAME
	int m_headOverride;           // 0x16c last value passed to HeadOverride. UNSURE-NAME
	float m_shieldTime;           // 0x170 time left on the shield. UNSURE-NAME
	float m_shieldDuration;       // 0x174 UNSURE-NAME
	int m_shieldTexture;          // 0x178 UNSURE-NAME
	int m_shieldMaterial;         // 0x17c UNSURE-NAME
	cTextureBlend m_forcedTexture;          // 0x180
	int m_forcedMaterial;               // 0x188
	Vector m_footContactPos;       // 0x18c last ground contact of the body; flame trails start here. UNSURE-NAME
	void SetForcedTexture(cTextureBlend&); // PS2 (no PC body; return type assumed)
};

#endif // MINIFIG_H
