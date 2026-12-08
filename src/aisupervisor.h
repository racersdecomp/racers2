#ifndef AISUPERVISOR_H
#define AISUPERVISOR_H

#include "gmglobals.h"
#include "aicommon.h"
#include "aiinput.h"
#include "objectlist.h"
#include "soundmanager.h"
#include "unk44ca50.h"
#include "uniquebricks.h"
#include "model.h"
#include "cinematicmanager.h"
#include "factoryrefs.h"
#include "aitrack.h"

inline int cAIWorld::TestPosition(Vector* p_pos)
{
	return ((cKillSphereSupervisor*) this)->TestPosition((float*) p_pos);
}

class cGeneralMobile;
class cCheckPointSupervisor;
class cCamera;

// Unit 0x4483b0 - 0x44b0d0: the abstract base of the AI driver objects (derived classes include
// the cBonusAIObject of 0x447190, vtables 0x5313c4 / 0x53175c / 0x53180c; its own vtable is
// 0x5318b0, shared slot 15 = 0x44a280). Together with the replay recorder cRacerGhostCar. All names
// are guesses.

// The manager at +0x88 of the AI object.
class cAIManager {
public:
	// 0x4b60d0 - 0x4b61f0 are cAISupervisor's (aitrack.h, r9 cluster).
	cAISupervisor* FUN_inline_Sup() { return (cAISupervisor*) this; }
	cAIEntity* GetAIObject(void* p_key) { return (cAIEntity*) FUN_inline_Sup()->GetAIObject((int) p_key); }
	cObject* RegisterObject(void* p_key, String24 p_name, int p_flag)
	{
		return FUN_inline_Sup()->RegisterObject((int) p_key, p_name, p_flag);
	}
	void ChangeRegisteredObject(void* p_a, void* p_b) { FUN_inline_Sup()->ChangeRegisteredObject((int) p_a, (int) p_b); }
	void FUN_00489970(void* p_a, int p_flag);      // 0x489970
};

// The 0x1e8 object (a driver): virtual 0x58, 0x5c and 0x60 take no arguments.
class cAIDriver {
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
};

// The input device of a controller record (virtual 0x18 takes a flag).
class cAIDevice {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18(int p_flag);
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual int VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
};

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
inline cAIOverlay* FUN_inline_AIOverlay() { return (cAIOverlay*) g_unk0x5544b4; }
// 0x56ec44 / 0x56ec48 / 0x56ec4c: the strongest sound being played, its volume and the object
extern float g_unk0x56ec44;
extern float g_unk0x56ec48;
extern class cLegoRacer* g_unk0x56ec4c;

// The object that is told when an AI object goes away (the global at 0x5543f8 viewed with this
// method).
class cAIRegistry {
public:
	void AssignController(cObject* p_object); // 0x409fc0: add to the list
	void UnassignController(cObject* p_object); // 0x409fe0: remove from the list
	void SetShieldAnimator(cRenderObject* p_model, int p_fade) // 0x45e9b0 (factoryrefs.h): set the fade (a float as raw bits)
	{
		((cGameManager*) this)->SetShieldAnimator(p_model, *(float*) &p_fade);
	}
};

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
// and plays them back. Created by FUN_004487b0 (0x46538 bytes).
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

struct sAIVoiceRecord;

// The processed controller state at +0xb4 / +0xc8 (16 bytes; 0x4b92b0 is another unit).
struct sAIAnalog {
	void CalculateEdgeValues(const sAIInput* p_state); // 0x4b92b0
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// The sub-object at +0xf8 of the AI object (0x44cb80 / 0x44cb90 / 0x44cbe0, another unit).
class cLegoRacer;
class cAITilt {
public:
	// unk44ca50.cpp: 0x44cb80 is the sUnk0x44cb80 constructor, 0x44cb90 / 0x44cbe0 the reset / update.
	void FUN_0044cb80() { ((sUnk0x44cb80*) this)->sUnk0x44cb80::sUnk0x44cb80(); }
	void FUN_0044cb90() { ((sUnk0x44cb90*) this)->FUN_0044cb90(); }
	void Update() { ((sUnk0x44cbe0*) this)->Update(); }

	float m_unk0x00;
	float m_unk0x04;
	cLegoRacer* m_unk0x08; // the owner
	Vector m_unk0x0c;
};

// The object at 0x554498 (0x405cf0 is another unit).
class cAIGlobal {
public:
	// 0x405cf0 is cLegoUniqueBlocks' (uniquebricks.h).
	void FindSeatPosition(int p_a, int p_b, void* p_c, int p_d)
	{
		((cLegoUniqueBlocks*) this)->FindSeatPosition(p_a, p_b, (Vector*) p_c, p_d);
	}
};

// Material description of the shield (0x58 bytes; 0x4c04e0 sets the name).
struct sAIShieldName {
	void FUN_004c04e0(const char* p_name) { ((sUnk0x4c06d0*) this)->FUN_004c04e0((char*) p_name); } // 0x4c04e0 (model.h)
};
struct sAIShieldDesc {
	int m_unk[27]; // 0x6c bytes; the name is copied to +0x4c (sMaterialInfo)
};

// The renderer at 0x549dfc as the shield code uses it.
class cAIRenderer {
public:
	int LoadMaterial(sAIShieldDesc* p_desc, int p_flag) { return ((cRenderer*) this)->LoadMaterial(p_desc, p_flag); } // 0x4c0770: create a material (model.h)
	int LoadTexture(const char* p_path, int p_a, int p_b, int p_c, int p_d) // 0x4c0b70: load a texture (model.h)
	{
		return ((cRenderer*) this)->LoadTexture(p_path, p_a, p_b, p_c, p_d);
	}
};

// The data in the description a driver is made from (the sObjectDesc head is 0x34 bytes).
struct sAIObjectDesc {
	char m_unk0x00[0x34];
	int m_unk0x34;   // 0x34 player index
	int m_unk0x38;   // 0x38
	int m_unk0x3c;   // 0x3c kind
	int m_unk0x40;   // 0x40 mode
	int m_unk0x44;   // 0x44 replay flags
	void* m_unk0x48; // 0x48 the object of the player
	int m_unk0x4c;   // 0x4c
	float m_unk0x50; // 0x50
	float m_unk0x54; // 0x54
	float m_unk0x58; // 0x58
};

// The per-player state table (0x45ba20 is the accessor of the singleton).
// (cinematicmanager.h cCinematicDirector)
class cAIPlayerStates {
public:
	int GetViewportState(int p_index) { return ((cCinematicDirector*) this)->GetViewportState(p_index); } // 0x45c210
};
// (0x45ba20 is cCinematicDirector::Instance, the singleton accessor)

cLegoRacer* FUN_004487b0(int p_player);
int __fastcall IsStealthy(cLegoRacer* p_object);

// Member types of cLegoRacer with the inline constructors the original's constructor 0x4484b0 expands
// (members in the init list, the vptr stored after them, K1).
// The control record at +0xb0 / +0xc4: both axes cleared through 0x448750, then the two flag bytes.
struct sAIInputRec : public sUnk0x448750 {
	sAIInputRec()
	{
		int i;
		for (i = 0; i < 2; i++) {
			SetAxis(i, 0);
		}
		m_unk0x00 = 0;
		m_buttons = 0;
	}
};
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
// The head of the surface record at +0xe4 (cWalkerSkeleton 0x452b30 writes 5 dwords: this, then the
// type short at 0xf4 and the short at 0xf6, which are cLegoRacer members: 0x4484b0 = 100 only that way).
// SIZE 0x10
struct sAISurface {
	sAISurface()
		: m_unk0x00(1.0f), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x0d(0), m_unk0x0e(0), m_unk0x0f(0)
	{
	}

	float m_unk0x00;         // 0x00
	int m_unk0x04;           // 0x04
	int m_unk0x08;           // 0x08
	unsigned char m_unk0x0c; // 0x0c
	unsigned char m_unk0x0d; // 0x0d
	unsigned char m_unk0x0e; // 0x0e
	unsigned char m_unk0x0f; // 0x0f
};
// The sub-object at +0xf8, its leading vector cleared by 0x44cb80.
struct sAITiltRec : public cAITilt {
	sAITiltRec() { FUN_0044cb80(); }
};
// The tail of the voice record at +0x1c4 (sAIVoiceRecord +4: a short and two bytes).
struct sAIVoiceTail {
	sAIVoiceTail() : m_unk0x00(-1), m_unk0x02(0xf), m_unk0x03(3) {}

	short m_unk0x00;         // 0x00
	unsigned char m_unk0x02; // 0x02
	unsigned char m_unk0x03; // 0x03
};
// The vectors at +0x130 / +0x14c and the quaternions: assign them through an Vector& / Quaternion& cast (a user
// operator= changes the copy, 0x43e710).
// A vector cleared component-wise in an init list.
// A quaternion built from a vector part (copied whole from a temporary) and w (b49 (a)).
struct sAIQuat : public Quaternion {
	sAIQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// SIZE 0x1f4
// VTABLE: LEGORACERS2 0x5318b0
class cLegoRacer : public cObject {
public:
	int IsControllerStillConnected(); // PS2 name (no PC body; return type not attested)
	virtual void InitialiseObject();                   // 0x448980 (not done)
	virtual int UpdateObject(float p_time);          // VTable0x18: 0x448fc0 (not done)
	virtual void ShutDownObject();                   // 0x448f40
	virtual void ProcessMessage(const String24* p_name, void* p_data); // 0x44a280 (cObject slot 15): handle a message
	virtual int GetObjectSize();                      // 0x4487a0: size
	// position
	// FUNCTION: LEGORACERS2 0x445f10 FOLDED
	virtual Vector* GetPosition() { return &m_unk0x14c; }
	// rotation
	// FUNCTION: LEGORACERS2 0x445f20 FOLDED
	virtual Quaternion* GetOrientation() { return &m_unk0x158; }
	virtual void SetPosition(Vector* p_pos, int p_flag) = 0;
	virtual void SetOrientation(Quaternion* p_rot, int p_flag) = 0;
	virtual void RepairRacer() = 0;
	virtual void HitThePits(float p_a) = 0; // (0x447c10 in cLegoNormalRacer: passed on to cLegoCar::NotifyPitFix)
	virtual void TurboBoost(float p_a) = 0; // (0x447bb0 in cLegoNormalRacer)
	virtual void SetDefaultMode() = 0;
	virtual void StopPlayerMoving(int p_flag) = 0;
	virtual void KillPlayerMotion() = 0;
	virtual void VTable0x7c(int p_flag) = 0;
	virtual void HitRacerWithWeapon(int p_a, float p_b, int* p_c) = 0;

	cLegoRacer(sObjectDesc* p_desc);

	int ProcessNormalRacerCamera(cCamera* p_camera, int* p_result, float p_distance, float p_height); // follow camera
	void LoadSounds();
	void SetRacerControl(int p_mode);
	void FreezePlayer(int p_flag);
	void ChangeCurrentMobile(cGeneralMobile* p_a, cGeneralMobile* p_b);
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
	void FUN_0044abd0(int p_index);
	void SetForcedTexture(sAIVoiceRecord* p_record);
	void SetForcedMaterial(int p_value);
	void ResetForcedTexture();
	void ResetForcedMaterial();
	void InitialiseShield();
	void ShutdownShield();
	void UpdateShield();
	void TriggerShield(float p_unused);
	int CanHaveShield();

	int m_unk0x58;                     // 0x58 player index (description +0x34)
	int m_unk0x5c;                     // 0x5c (description +0x38)
	int m_unk0x60;                     // 0x60 (bergai.cpp)
	int m_unk0x64;                     // 0x64
	int m_unk0x68;                     // 0x68 mode
	int m_unk0x6c;                     // 0x6c
	int m_unk0x70;                     // 0x70
	float m_unk0x74;                   // 0x74
	float m_unk0x78;                   // 0x78
	float m_unk0x7c;                   // 0x7c
	int m_unk0x80;                     // 0x80
	int m_unk0x84;                     // 0x84
	cAIManager* m_unk0x88;             // 0x88
	cObject* m_unk0x8c;                // 0x8c
	String24 m_unk0x90;                 // 0x90
	cObject* m_unk0xa8;                // 0xa8
	int m_unk0xac;                     // 0xac
	sAIInputRec m_unk0xb0;             // 0xb0
	sAIAnalogRec m_unk0xb4;            // 0xb4
	sAIInputRec m_unk0xc4;             // 0xc4
	sAIAnalogRec m_unk0xc8;            // 0xc8
	unsigned int m_unk0xd8;            // 0xd8
	int m_unk0xdc;                     // 0xdc
	int m_unk0xe0;                     // 0xe0
	sAISurface m_unk0xe4;              // 0xe4 surface record, written by cWalkerSkeleton 0x452b30
	short m_unk0xf4;                   // 0xf4 surface type
	short m_unk0xf6;                   // 0xf6
	sAITiltRec m_unk0xf8;              // 0xf8 (its +4 is read by cWalkerSkeleton 0x452dd0)
	float m_unk0x110;                 // 0x110 (stun / slip, 0 - 1)
	int m_unk0x114;                    // 0x114
	int m_unk0x118;                    // 0x118
	cRacerGhostCar* m_unk0x11c;             // 0x11c
	struct sAIState* m_unk0x120;       // 0x120
	int m_unk0x124;                    // 0x124
	float m_unk0x128;                  // 0x128
	float m_unk0x12c;                  // 0x12c (90.0 at init, 0x448980)
	Vector m_unk0x130;                // 0x130
	sAIQuat m_unk0x13c;                // 0x13c
	Vector m_unk0x14c;                // 0x14c
	sAIQuat m_unk0x158;                // 0x158
	char m_unk0x168[0x190 - 0x168];    // 0x168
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
	int m_unk0x1c4;                    // 0x1c4
	sAIVoiceTail m_unk0x1c8;           // 0x1c8 (with 0x1c4: the voice record, 0x44ace0)
	int m_unk0x1cc;                    // 0x1cc
	cSoundVoice* m_unk0x1d0[6];        // 0x1d0
	cObject* m_unk0x1e8;               // 0x1e8
	int m_unk0x1ec;                    // 0x1ec
	void* m_unk0x1f0;                  // 0x1f0
};

struct sAIVoiceRecord {
	int m_unk0x00;
	short m_unk0x04;
	char m_unk0x06;
	char m_unk0x07;
};

struct sAIState {
	char m_unk0x00[0x2c];
	int m_unk0x2c; // 0x2c lap
	int m_unk0x30; // 0x30 laps
	char m_unk0x34[4];
	unsigned int m_unk0x38; // 0x38 flags
	int m_unk0x3c; // 0x3c
};

// Concrete AI object classes made by FUN_004487b0 (0x4472c0 is unk447190.h cLegoNormalRacer; the other two are
// cluster ci-ui's (g12 / g22) AI classes: placeholders of the right size).
// The big stompy mech racer (unit 0x445bd0, mech.cpp / mech.h): the AI object of the "BIG STOMPY MECH RACER" (vtable 0x53175c).
// SIZE 0x228 (0x445ef0)
class cMechBody;
class cAnimMaster; // animmaster.h
// VTABLE: LEGORACERS2 0x53175c
class cLegoMechRacer : public cLegoRacer {
public:
	void ModeJumping(float p_time); // PS2 name (no PC body; return type not attested)
	cLegoMechRacer(sObjectDesc* p_desc);        // 0x445ef0
	virtual void InitialiseObject();                   // 0x445f40
	virtual int UpdateObject(float p_time);          // VTable0x18: 0x4461e0
	virtual void ShutDownObject();                   // 0x446180
	virtual int GetObjectSize();                      // 0x445f30
	virtual void SetPosition(Vector* p_pos, int p_flag); // 0x446640
	virtual void SetOrientation(Quaternion* p_rot, int p_flag); // 0x43e710 (folded with the 0x43e0e0 class's)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void RepairRacer() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void HitThePits(float) {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void TurboBoost(float) {}
	virtual void SetDefaultMode();                     // 0x4463b0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void StopPlayerMoving(int) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void KillPlayerMotion() {}
	virtual void VTable0x7c(int p_flag);           // 0x446630
	virtual void HitRacerWithWeapon(int p_a, float p_b, int* p_c); // 0x4466b0

	void ChangeMechMode(int p_mode);
	void InitModeStanding();
	void ModeStanding(float p_time);
	void FUN_004464c0();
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
inline cObject** FUN_inline_AIPlayers() { return (cObject**) g_unk0x5544dc; }

#endif // AISUPERVISOR_H
