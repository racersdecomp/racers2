#ifndef CAMERARIG_H
#define CAMERARIG_H

#include "stubs.h"
#include "minifigfactory.h" // cBodypartManager (g_unk0x554494)
#include "terrain.h"
#include "animmaster.h"
#include "splineskeleton.h"

// Unit 0x47bf90 - 0x47ca60: a camera director that owns a camera object (0x4d62b0, type 7), cross
// fades between two views and follows a target. All class names are guesses; the only strings are
// "NoName" and "noname". Callees that are not decompiled yet are declared here and given stubs
// in stubs.cpp.

struct sCamInfo {
	char m_unk0x00[0x144];
	float m_unk0x144; // 0x144
};

// The owner's animation master (*(owner + 0x1e4)): cAnimMaster (animmaster.h). The track's
// m_unk0x04 is read as the playing animation's info.
typedef cAnimMaster cUnk0x4c55f0;
inline sCamInfo* FUN_inline_TrackInfo(cAnimPlayer* p_track)
{
	return (sCamInfo*) p_track->m_entry;
}

// Second base of the owner (at +0x58): slots 8 and 9 position and orient it.
class cUnk0x47c940Host {
public:
	virtual void VTable0x00() {}
	virtual void VTable0x04() {}
	virtual void VTable0x08() {}
	virtual void VTable0x0c() {}
	virtual void VTable0x10() {}
	virtual void VTable0x14() {}
	virtual void VTable0x18() {}
	virtual void VTable0x1c() {}
	virtual void FUN_SetPos(const Vector* p_pos) {} // 0x20
	virtual void FUN_SetRot(const Quaternion* p_rot) {} // 0x24
};

// The thing the camera follows: slot 5 returns its position, slot 7 its rotation.
class cCamTarget {
public:
	virtual void VTable0x00() {}
	virtual void VTable0x04() {}
	virtual void VTable0x08() {}
	virtual void VTable0x0c() {}
	virtual void VTable0x10() {}
	virtual const Vector* FUN_GetPos() { return 0; } // 0x14
	virtual void VTable0x18() {}
	virtual Quaternion* FUN_GetRot() { return 0; }       // 0x1c
};

struct sCamSub {
	void PickExpression(int p_a); // cLegoMiniFig's (minifig.h; inline in camerarig.cpp)

	char m_unk0x00[0x84];
	int m_unk0x84; // 0x84
};

struct sCamPlayerInfo {
	char m_unk0x00[0x3c];
	int m_unk0x3c; // 0x3c
};

struct sCamPlayerSub {
	char m_unk0x00[0x64];
	struct sCamOwner* m_owner; // 0x64
};

// A player object (0x447a00 is one of its methods).
class cCamPlayer {
public:
	void SetModeStanding();

	char m_unk0x00[0x120];
	sCamPlayerInfo* m_info;    // 0x120
	char m_unk0x124[0x1f4 - 0x124];
	sCamPlayerSub* m_sub;      // 0x1f4
};

// Game parameters (pointer at 0x53e3c0): sGameState (terrain.h) has the list of players.
typedef sGameState sCamParams;

// The character cache 0x47b590 / 0x47b670: cActorFactory (sharedchars.h).

// The owner (the first member of the director).
struct sCamOwner {
	void HeadOverride(int p_a);

	char m_unk0x00[0x58];
	cUnk0x47c940Host m_host;       // 0x58
	char m_unk0x5c[0x18c - 0x5c];
	unsigned int m_flags;          // 0x18c
	char m_unk0x190[0x1e4 - 0x190];
	cUnk0x4c55f0* m_display;       // 0x1e4
	char m_unk0x1e8[0x39c - 0x1e8];
	sCamSub* m_unk0x39c;           // 0x39c
};

// The camera object created at 0x4d62b0 (0xc0 bytes, type 7, vtable 0x536a54) = cSplineSkeleton.
class cUnk0x4d62b0 {
public:
	virtual void VTable0x00(int p_free) {}
	virtual void VTable0x04() {}
	virtual void VTable0x08() {}
	virtual void VTable0x0c() {}
	virtual void FUN_004d6350() {} // 0x10
	virtual void VTable0x14() {}
	virtual void VTable0x18() {}
	virtual void ShutDownObject() {} // 0x1c

	// The methods are cSplineSkeleton's (splineskeleton.h, engine cluster); this class is its view.
	void SetSplineAndSkeleton(int p_a, sCamOwner* p_owner)
	{
		((cSplineSkeleton*) this)->SetSplineAndSkeleton((cSplineObject*) p_a, (cObject*) (void*) p_owner);
	}
	void StartMotion() { ((cSplineSkeleton*) this)->StartMotion(); }
	void FUN_004d65a0() { ((cSplineSkeleton*) this)->FUN_004d65a0(); }

	int m_unk0x04;
	unsigned int m_flags; // 0x08
	char m_unk0x0c[0x90];
	unsigned int m_unk0x9c; // 0x9c
};

// SIZE 0x94 or more
class cScriptActor {
public:
	cScriptActor();
	~cScriptActor() {} // (the cutscene deletes an array of them)
	void Initialise();
	void Shutdown();
	void StartScript();
	void EndScript();
	void Update(float p_dt);
	void SetNextAnim(String24* p_name, float p_a, float p_b);
	void SetNextExpression(int p_state, float p_length);
	void StartMotion(int p_a);
	void StopMotion();
	void SetPosition(const Vector* p_pos);
	void SetOrientation(const Quaternion* p_rot);
	void LinkToMobile(cCamTarget* p_target, const Vector* p_offset);
	void SetupPodiumActor();

	void SetSkeleton(sCamOwner* p_owner); // out of line (called by the cutscene)
	void SetFaceTexturesRequired(); // out of line (called by the event list, eventlist.cpp)

	sCamOwner* m_owner;      // 0x00
	int m_mode;              // 0x04 7 and 8 look for a human player
	sCamSub* m_unk0x08;      // 0x08
	String24 m_nameA;         // 0x0c
	int m_unk0x24;           // 0x24
	String24 m_nameB;         // 0x28
	float m_unk0x40;         // 0x40
	float m_unk0x44;         // 0x44
	int m_unk0x48;           // 0x48 a switch is pending
	float m_elapsed;         // 0x4c
	float m_duration;        // 0x50
	int m_slot;              // 0x54
	float m_scale[2];        // 0x58
	float m_rate[2];         // 0x60
	int m_state;             // 0x68 10 = idle
	float m_stateTime;       // 0x6c
	float m_stateLength;     // 0x70
	int m_toggle;            // 0x74
	float m_nextTime;        // 0x78
	cUnk0x4d62b0* m_camera;  // 0x7c
	int m_following;         // 0x80
	cCamTarget* m_target;    // 0x84
	Vector m_offset;          // 0x88
};

extern float g_unk0x572b58; // written by another unit

#endif // CAMERARIG_H
