#ifndef AISUPERVISOR_H
#define AISUPERVISOR_H

#include "aitrack.h"

#include "gamemanager.h"
#include "textureblend.h"
#include "aicommon.h"
#include "aiinput.h"
#include "objectlist.h"
#include "unk44ca50.h"
#include "surfacemanager.h"

class cSoundVoice;
class cAISupervisor;
class cKillSphereSupervisor;

inline int cAIWorld::TestPosition(Vector* p_pos)
{
	return ((cKillSphereSupervisor*) this)->TestPosition(*p_pos);
}

class cGeneralMobile;
class cCheckPointSupervisor;
class cCamera;
struct cCheckPointObjectInfo;

// Unit 0x4483b0 - 0x44b0d0: the abstract base of the AI driver objects (derived classes include
// the cBonusAIObject of 0x447190, vtables 0x5313c4 / 0x53175c / 0x53180c; its own vtable is
// 0x5318b0, shared slot 15 = 0x44a280). Together with the replay recorder cRacerGhostCar. All names
// are guesses.

// The object at 0x5544b4 (virtual 0x68 takes the data of a message, 0x6c nothing).
class cAIOverlay {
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
	virtual void VTable0x68(void* p_data);
	virtual void VTable0x6c();
};

// Message record: the sender and the data.
struct sAIMessage {
	void* m_unk0x00; // 0x00
	void* m_unk0x04; // 0x04
};

// 0x554484 is the cStoryManager (gameprogress.h, used directly); 0x5544b4 bonusgame.h's cBonusGameManager, viewed here.
class cBonusGameManager;
inline cAIOverlay* FUN_inline_AIOverlay() { return (cAIOverlay*) gTheGameManager.m_pBonusGameManager; }
// 0x56ec44 / 0x56ec48 / 0x56ec4c: the strongest sound being played, its volume and the object


// The object whose +0x70 the replay sets.
struct sAIReplayTarget {
	char m_unk0x00[0x70];
	float m_unk0x70; // 0x70
};

// One recorded frame: a position and a packed rotation.
// SIZE 0x10
struct sAIReplayEntry {
	Vector m_pos;       // 0x00
	sPackedQuat m_rot; // 0x0c
};

// Replay recorder: records 18000 positions, 0x10 bytes each (a position and a packed rotation)
// and plays them back. Created by cLegoRacer::CreateARacer (0x4487b0; 0x46538 bytes).
// SIZE 0x46538
class cRacerGhostCar {
public:
	cRacerGhostCar(unsigned int p_flags);              // 0x44a590
	void ResetGhostCar(sAIReplayTarget* p_object);  // restart
	void OverlayGhostDataForFrame(sAIReplayTarget* p_object);          // play back one frame
	void GenerateGhostDataForFrame();                           // record one frame
	void GhostLapChecker(int p_save);                 // finish recording

	int m_unk0x00;                    // 0x00 state
	int m_unk0x04;                    // 0x04
	unsigned int m_unk0x08;           // 0x08 frame counter
	unsigned int m_unk0x0c;           // 0x0c entries used
	unsigned int m_unk0x10;           // 0x10
	sAIReplayEntry m_unk0x14[18000];  // 0x14
	Vector m_unk0x46514;               // 0x46514
	Quaternion m_unk0x46520;               // 0x46520
	int m_unk0x46530;                 // 0x46530
	int m_unk0x46534;                 // 0x46534
};

// The processed controller state at +0xb4 / +0xc8 (16 bytes; 0x4b92b0 is another unit).
struct sAIAnalog {
	void CalculateEdgeValues(const sAIInput* p_state); // 0x4b92b0
	// Zeroes the record from the last field down (InitialiseObject; the PS2 constructor stores 0xc0 .. 0xb4 in the
	// same order). UNSURE-NAME
	void Clear()
	{
		m_unk0x0c = 0;
		m_unk0x08 = 0;
		m_unk0x04 = 0;
		m_unk0x00 = 0;
	}
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

class cInputDevice; // inputdevice.h

// The sub-object at +0xf8 of the AI object (0x44cb80 / 0x44cb90 / 0x44cbe0, another unit).
class cLegoRacer;
class cAITilt {
public:
	// unk44ca50.cpp: 0x44cb80 is the cMagnaTrack constructor, 0x44cb90 / 0x44cbe0 the reset / update.
	void FUN_0044cb80() { ((cMagnaTrack*) this)->cMagnaTrack::cMagnaTrack(); }
	void FUN_0044cb90() { ((sUnk0x44cb90*) this)->FUN_0044cb90(); }
	void Update() { ((cMagnaTrack*) this)->Update(); }

	float m_unk0x00;
	float m_unk0x04;
	cLegoRacer* m_unk0x08; // the owner
	Vector m_unk0x0c;
};

// Material description of the shield (0x58 bytes; 0x4c04e0 sets the name).
struct sAIShieldName {
	void SetAnimName(const char* p_name) { ((cMaterial*) this)->SetAnimName((char*) p_name); } // 0x4c04e0 (model.h)
};
struct sAIShieldDesc {
	int m_unk[27]; // 0x6c bytes; the name is copied to +0x4c (sMaterialInfo)
};

// (0x45ba20 is cCinematicDirector::Instance, the singleton accessor)


// Member types of cLegoRacer with the inline constructors the original's constructor 0x4484b0 expands
// (members in the init list, the vptr stored after them, K1).
// The analog state at +0xb4 / +0xc8: cleared from the last field down.
struct sAIAnalogRec : public sAIAnalog {
	sAIAnalogRec()
	{
		m_unk0x0c = 0;
		m_unk0x08 = 0;
		m_unk0x04 = 0;
		m_unk0x00 = 0;
	}
};
// The sub-object at +0xf8, its leading vector cleared by 0x44cb80.
struct sAITiltRec : public cAITilt {
	sAITiltRec() { FUN_0044cb80(); } // PS2? cMagnaTrack::cMagnaTrack
};
// The force-feedback record at +0x1ec: the sine-periodic force flag and the device (PS2 stores through the
// sub-object pointer, 0x445640). Its two inline members are defined in legocar.cpp, their only user.
struct sLegoCarForceFeedback {
	sLegoCarForceFeedback() : m_sinePlaying(0), m_device(0) {}

	void SetLoad(float p_load, float p_speed);
	void SetRevs(float p_gear, float p_speed);

	int m_sinePlaying;      // 0x00 the sine-periodic force is on
	cInputDevice* m_device; // 0x04 force-feedback device (the controller device when IsAForceFeedbackDevice)
};
// The vectors at +0x130 / +0x14c and the quaternions: assign them through an Vector& / Quaternion& cast (a user
// operator= changes the copy, 0x43e710).
// A vector cleared component-wise in an init list.
// A quaternion built from a vector part (copied whole from a temporary) and w (b49 (a)).
struct sAIQuat : public Quaternion {
	sAIQuat(const Vector& p_v, float p_w)
	{
		Vector::operator=(p_v);
		m_w = p_w;
	}
};

// The follow camera's state of the last frame (ProcessNormalRacerCamera), inside cLegoRacer at 0x168.
// SIZE 0x24
struct sRacerFollowCamera {
	Vector m_delta;   // 0x00 eye - target of the last frame
	Vector m_forward; // 0x0c last car forward not parallel to the lift vector
	Vector m_eye;     // 0x18 last eye position ((0, 200, 0) at init)
};

// cRacerGhostCar::m_unk0x46530 (bits 3-4 of the ghost mode flags): 1 records a ghost, 2 plays it back. UNSURE-NAME
enum eGhostMode { tGhostModeRecord = 1, tGhostModePlayback = 2 };

// cLegoRacer::m_unk0xdc, named after the PS2 SetModeDriving / SetModeOnFoot / SetModeStanding and BeginCutScene that
// write it (the mech's 6..8 are mech.cpp's eMechMode). UNSURE-NAME
enum eRacerMode {
	tRacerModeDriving = 1,
	tRacerModeOnFoot = 2,
	tRacerModeStanding = 4,
	tRacerModeCutScene = 5
};

// SIZE 0x1f4
// VTABLE: LEGORACERS2 0x5318b0
class cLegoRacer : public cObject {
public:
	// PS2 names the type; UNSURE-NAME: the enumerators are ours, from the .vag list LoadSounds fills m_unk0x1d0 with.
	enum eRacerSounds { tSoundCheckpoint = 0, tSoundFinalLap = 1, tSoundWin = 2, tSoundLose = 3, tSoundGold = 4, tSoundCarBonus = 5 };
	static cLegoRacer* CreateARacer(int p_player); // 0x4487b0 (PS2 cLegoRacer::CreateARacer)
	static float m_CDMutedForFanfare; // PS2 cLegoRacer::m_CDMutedForFanfare (0x56ec44)
	static float m_CDOrigVolBeforeMute; // PS2 cLegoRacer::m_CDOrigVolBeforeMute (0x56ec48)
	static cLegoRacer* m_CDMuteLastRacer; // PS2 cLegoRacer::m_CDMuteLastRacer (0x56ec4c)
	int IsControllerStillConnected(); // PS2 name (no PC body; return type not attested)
	int IsStealthy(); // 0x44b0a0
	virtual void InitialiseObject();                   // 0x448980 (not done)
	virtual int UpdateObject(float p_time);          // VTable0x18: 0x448fc0 (not done)
	virtual void ShutDownObject();                   // 0x448f40
	virtual void ProcessMessage(String24& p_name, void* p_data); // 0x44a280 (cObject slot 15): handle a message
	virtual int GetObjectSize();                      // 0x4487a0: size
	// position
	// FUNCTION: LEGORACERS2 0x445f10 FOLDED
	virtual Vector* GetPosition() { return &m_position; }
	// rotation
	// FUNCTION: LEGORACERS2 0x445f20 FOLDED
	virtual Quaternion* GetOrientation() { return &m_orientation; }
	virtual void SetPosition(const Vector& p_pos, int p_flag) = 0;
	virtual void SetOrientation(const Quaternion& p_rot, int p_flag) = 0;
	virtual void RepairRacer() = 0;
	virtual void HitThePits(float p_a) = 0; // (0x447c10 in cLegoNormalRacer: passed on to cLegoCar::NotifyPitFix)
	virtual void TurboBoost(float p_a) = 0; // (0x447bb0 in cLegoNormalRacer)
	virtual void SetDefaultMode() = 0;
	virtual void StopPlayerMoving(int p_flag) = 0;
	virtual void KillPlayerMotion() = 0;
	virtual void SetIgnorePlayerInputs(int p_flag) = 0; // VTable0x7c
	virtual void HitRacerWithWeapon(int p_a, float p_b, void* p_c) = 0;

	cLegoRacer(sInitLegoRacer* p_desc);

	int ProcessNormalRacerCamera(cCamera* p_camera, int& p_result, float p_distance, float p_height); // follow camera
	void LoadSounds();
	void SetRacerControl(int p_mode);
	void FreezePlayer(int p_flag);
	void ChangeCurrentMobile(cGeneralMobile* p_a, cGeneralMobile* p_b);
	cGeneralMobile* GetCurrentMobile() { return m_currentMobile; }
	// op63: were raw-offset file-local readers in battlemanager.cpp / carai.cpp. UNSURE-NAME
	int GetPlayerId() const { return m_unk0x5c; }
	int GetPlayerKind() const { return m_unk0x6c; }
	float GetUnk0x190() const { return m_unk0x190; }
	void StartSequenceInitiated();
	void UpdateRage(float p_time);
	void CheckRage(float p_time);
	void BeginCutScene();
	void EndCutScene();
	sAIInput* GetControlData(int p_flag);
	sAIAnalog* GetEdgeControlData(int p_flag);
	void SetIgnoreControllerInputs(int p_flag);
	int GetCinematicInterestRating();
	void RemoveSounds();
	void PlaySound(eRacerSounds p_index) const;
	void SetForcedTexture(const cTextureBlend* p_texture);
	void SetForcedMaterial(int p_value);
	void ResetForcedTexture();
	void ResetForcedMaterial();
	void InitialiseShield();
	void ShutdownShield();
	void UpdateShield();
	void TriggerShield(float p_unused);
	int CanHaveShield();
	// Inline getters (legocar.cpp, legobrick.cpp and stealth.cpp each read 0x70 through one).
	float FUN_inline_GetUnk0x70() { return m_unk0x70; }
	Quaternion& FUN_inline_GetTilt() { return m_tilt; } // wheelie tilt (car2: cLegoWheel::StoreSubFrameState 0x44bde0)
	float FUN_inline_GetUnk0x1b0() { return m_unk0x1b0; }
	// Ticks one countdown timer (the identical 0x1a0 / 0x1a4 blocks in UpdateObject): returns 1 when it ran out.
	int FUN_inline_CountDown(float& p_timer, float p_dt)
	{
		if (p_timer > 0.0f) {
			p_timer = p_timer - p_dt;
			if (p_timer < 0.0f) {
				p_timer = 0.0f;
				return 1;
			}
		}
		return 0;
	}

	int m_unk0x58;                     // 0x58 player index (description +0x34)
	int m_unk0x5c;                     // 0x5c (description +0x38)
	int m_unk0x60;                     // 0x60 (bergai.cpp)
	int m_unk0x64;                     // 0x64
	int m_unk0x68;                     // 0x68 mode
	int m_unk0x6c;                     // 0x6c
	float m_unk0x70;                   // 0x70 (stealth fade; 1.0 / 0.75 written by the ghost car 0x44a5c0)
	float m_unk0x74;                   // 0x74
	float m_unk0x78;                   // 0x78
	float m_unk0x7c;                   // 0x7c
	int m_unk0x80;                     // 0x80
	cCamera* m_unk0x84;                // 0x84 the only camera to render in, when m_unk0x80 is 0
	cAISupervisor* m_unk0x88;          // 0x88 (PS2 cAISupervisor)
	cObject* m_unk0x8c;                // 0x8c
	String24 m_unk0x90;                 // 0x90
	cCamera* m_unk0xa8;                // 0xa8 the racer's camera (bonus games: SetCameraActive)
	int m_unk0xac;                     // 0xac
	sRawInput m_unk0xb0;               // 0xb0
	sAIAnalogRec m_unk0xb4;            // 0xb4
	sRawInput m_unk0xc4;               // 0xc4
	sAIAnalogRec m_unk0xc8;            // 0xc8
	unsigned int m_unk0xd8;            // 0xd8
	int m_unk0xdc;                     // 0xdc
	int m_unk0xe0;                     // 0xe0
	sSurface m_unk0xe4;                // 0xe4 the surface under the racer (PS2 sPhysicalSurfaceProps), written by cWalkerSkeleton 0x452b30
	sAITiltRec m_unk0xf8;              // 0xf8 (its +4 is read by cWalkerSkeleton 0x452dd0)
	float m_unk0x110;                 // 0x110 (stun / slip, 0 - 1)
	int m_unk0x114;                    // 0x114
	int m_unk0x118;                    // 0x118
	cRacerGhostCar* m_unk0x11c;             // 0x11c
	cCheckPointObjectInfo* m_unk0x120; // 0x120 race progress (cCheckPointSupervisor::RegisterObject)
	float m_unk0x124;                  // 0x124 start-line boost power (startlights.cpp)
	float m_unk0x128;                  // 0x128
	float m_unk0x12c;                  // 0x12c (90.0 at init, 0x448980)
	Vector m_unk0x130;                // 0x130
	sAIQuat m_tilt;                // 0x13c
	Vector m_position;                // 0x14c
	sAIQuat m_orientation;                // 0x158
	sRacerFollowCamera m_followCamera; // 0x168
	int m_unk0x18c;                    // 0x18c
	float m_unk0x190;                  // 0x190
	float m_unk0x194;                  // 0x194
	float m_unk0x198;                  // 0x198
	float m_unk0x19c;                  // 0x19c
	float m_unk0x1a0;                  // 0x1a0
	float m_unk0x1a4;                  // 0x1a4
	float m_unk0x1a8;                  // 0x1a8
	float m_unk0x1ac;                  // 0x1ac
	float m_unk0x1b0;                  // 0x1b0
	int m_unk0x1b4;                    // 0x1b4
	int m_unk0x1b8;                    // 0x1b8
	int m_unk0x1bc;                    // 0x1bc
	int m_unk0x1c0;                    // 0x1c0
	cTextureBlend m_forcedTexture;          // 0x1c4 forced (shield) texture, applied to the model with m_forcedMaterial
	int m_forcedMaterial;                    // 0x1cc
	cSoundVoice* m_unk0x1d0[6];        // 0x1d0
	cGeneralMobile* m_currentMobile;        // 0x1e8 the current mobile (ChangeCurrentMobile)
	sLegoCarForceFeedback m_unk0x1ec;  // 0x1ec force-feedback record (m_device at 0x1f0: the controller device when IsAForceFeedbackDevice)
	// PS2 cLegoRacer::HasAIReachedTarget() (dead-stripped on PS2, no PC body); int as the AI objects' own
	// HasAIReachedTarget (aicontroller.h, carai.h).
	int HasAIReachedTarget();
};

// Concrete AI object classes made by cLegoRacer::CreateARacer (0x4487b0) (0x4472c0 is unk447190.h cLegoNormalRacer; the other two are
// cluster ci-ui's (g12 / g22) AI classes: placeholders of the right size).
// The big stompy mech racer (unit 0x445bd0, mech.cpp / mech.h): the AI object of the "BIG STOMPY MECH RACER" (vtable 0x53175c).
// SIZE 0x228 (0x445ef0)
class cMechBody;
class cAnimMaster; // animmaster.h
// VTABLE: LEGORACERS2 0x53175c
class cLegoMechRacer : public cLegoRacer {
public:
	void ModeJumping(float p_time); // empty on PC (mech.cpp; folded into the shared ret 4 at 0x4ef550)
	cLegoMechRacer(sInitLegoRacer* p_desc);        // 0x445ef0
	virtual void InitialiseObject();                   // 0x445f40
	virtual int UpdateObject(float p_time);          // VTable0x18: 0x4461e0
	virtual void ShutDownObject();                   // 0x446180
	virtual int GetObjectSize();                      // 0x445f30
	virtual void SetPosition(const Vector& p_pos, int p_flag); // 0x446640
	virtual void SetOrientation(const Quaternion& p_rot, int p_flag); // 0x43e710 (folded with the 0x43e0e0 class's)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void RepairRacer() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void HitThePits(float) {}
	virtual void TurboBoost(float p_a); // out of line empty (PS2)
	virtual void SetDefaultMode();                     // 0x4463b0
	virtual void StopPlayerMoving(int p_flag); // out of line empty (PS2)
	virtual void KillPlayerMotion(); // out of line empty (PS2)
	virtual void SetIgnorePlayerInputs(int p_flag);           // VTable0x7c: 0x446630
	virtual void HitRacerWithWeapon(int p_a, float p_b, void* p_c); // 0x4466b0

	// Run animation scale (PS2 cLegoMechRacer statics, the Lego Mech Racer.cpp dead-data list; mech.cpp)
	static const float m_MinRunScale;
	static const float m_MaxRunScale;
	static const float m_RunScaleAddition;
	static const float m_IdleToRunFade;

	void ChangeMechMode(int p_mode);
	void InitModeStanding();
	void ModeStanding(float p_time);
	void FUN_004464c0(); // PS2? cLegoMechRacer::InitModeRunning
	void ModeRunning(float p_time);
	void InitModeJumping();
	void SetupFootsteps();
	void ShutdownFootsteps();

	cMechBody* m_unk0x1f4;           // 0x1f4 the body (a skeleton mobile)
	cAnimMaster* m_unk0x1f8;         // 0x1f8 the body's animation master
	int m_unk0x1fc;                  // 0x1fc IDLE_LOOP animation
	int m_unk0x200;                  // 0x200
	int m_unk0x204;                  // 0x204 SUPERRUN_LOOP animation
	char m_unk0x208[0x214 - 0x208];  // 0x208
	Vector m_unk0x214;                // 0x214
	float m_unk0x220;                // 0x220
	float m_unk0x224;                // 0x224
};

// 0x43e0e0 is bergai.h's cLegoBergRacer (the Berg).

// The preallocated descriptions and the objects of the players.
// 0x5544dc is cinematicmanager.h's int array.
inline cObject** FUN_inline_AIPlayers() { return (cObject**) gTheGameManager.m_pCameras; }

#endif // AISUPERVISOR_H
