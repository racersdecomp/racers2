#ifndef EVENT_H
#define EVENT_H

#include "objectlist.h"
#include "cinematiccamera.h"
#include "cinematicmanager.h"
#include "camerarig.h"
#include "spinner.h"

class cCinematicSpline;
class cScriptActor;
class cEventList;
typedef cCinematicSpline cEventBuffer;
typedef cScriptActor cEventActor;

// cEvent::m_type, named after the subclass that passes it (8, 12, 16, 19: class not identified). UNSURE-NAME
enum eEventType {
	tEventSound = 0,
	tEventCinematic = 1,
	tEventTextBox = 2,
	tEventAnimation = 3,
	tEventExpression = 4,
	tEventActorPosition = 5,
	tEventActorMotion = 6,
	tEventActorLink = 7,
	tEventScreenFade = 9,
	tEventCameraShake = 10,
	tEventSmoke = 11,
	tEventMobilePosition = 13,
	tEventMobileMotion = 14,
	tEventMobileFade = 15,
	tEventJibber = 17,
	tEventRenderSleep = 18
};

// The shot kind (the "$shot" tokens, 1 - 9): camera source (fixed / object / path) x look-at target (static /
// object / path). The values are the indices of the PS2 UpdateShot<Source><Target> family (g_cineUpdateTable);
// 7 (PathStatic) has no PC body and is promoted to 8 by cCinematicEvent::Initialise. UNSURE-NAME
enum eShotKind {
	tShotFixedStatic = 1,
	tShotFixedObject,
	tShotFixedPath,
	tShotObjectStatic,
	tShotObjectObject,
	tShotObjectPath,
	tShotPathStatic,
	tShotPathObject,
	tShotPathPath
};

// Camera state copied by cCinematicCamera::FUN_0045bcc0, 0x5c bytes; it is also the state of a shot
// event (cCinematicEvent::m_shot). The first dword is the shot kind (1 - 9 = the "$shot" tokens).
// SIZE 0x5c
struct sShotStateData {
	int m_kind;      // 0x00
	int m_unk0x04;   // 0x04
	int m_unk0x08;   // 0x08
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
	void* m_unk0x14; // 0x14 pointer to a position (an object's +0x58)
	int m_unk0x18;   // 0x18
	Vector m_unk0x1c; // 0x1c
	Vector m_unk0x28; // 0x28
	void* m_unk0x34; // 0x34
	float m_unk0x38; // 0x38
	Vector m_unk0x3c; // 0x3c
	void* m_unk0x48; // 0x48
	void* m_unk0x4c; // 0x4c
	void* m_unk0x50; // 0x50
	float m_unk0x54; // 0x54
	float m_unk0x58; // 0x58
};

// The flag bits of cObject::m_flags that the events set.
struct sFlagBits {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_bit4 : 1;
};

// The constructor copies the default (a rep movsd of 0x17 dwords).
// SIZE 0x5c
struct sShotState : public sShotStateData {
	sShotState() { *(sCineEntry*) this = cCinematicOperator::m_ClearShot; } // the default (cinematicmanager.h)
};

// Object with a position at +0x58 (the event list's actors).
class cEventObject : public cObject {
public:
	virtual int GetObjectSize() { return 0; }
	Vector m_pos; // 0x58
	Quaternion m_rot; // 0x64
};

// Object with an embedded body at +0x58.
class cEventMobile : public cObject {
public:
	virtual int GetObjectSize() { return 0; }
	void CalculateRotationQuat() { ((cSpinner*) this)->CalculateRotationQuat(); } // (spinner.h)
	char m_unk0x58[0xc]; // 0x58 (the body)
	float m_unk0x64;     // 0x64
};

// The camera target of a shot: a cAtomPhysics (vtable 0x531c3c) whose slot 0x48 is the scalar deleting
// destructor.
class cShotTarget {
public:
	virtual void IsMobile() = 0;
	virtual void GetPhysicsGroup() = 0;
	virtual void CanBePutToSleep() = 0;
	virtual void GetSurfacePropsAtPos() = 0;
	virtual void CollisionEffectCallBack() = 0;
	virtual void GetPos() = 0;
	virtual void GetMatrix() = 0;
	virtual void GetRot() = 0;
	virtual void SetPos() = 0;
	virtual void SetRot() = 0;
	virtual void GetpParentPhysics() = 0;
	virtual void UpdatePhysics() = 0;
	virtual void PreparePhysics() = 0;
	virtual void PreventCollisionImpulse() = 0;
	virtual void StoreSpecialContact() = 0;
	virtual void CollisionCallBack() = 0;
	virtual void StoreOldPQ() = 0;
	virtual void GetOldPQ() = 0;
	virtual ~cShotTarget() {}
};


// Unit 0x480360 - 0x481020: the event classes of the cinematic / animation script ("$shot", "$sound",
// "$trigger" ... in the script files under GAME DATA\SCRIPTS). The script parser (0x47c000 - 0x480360)
// fills in an sEventDesc on the stack and constructs one of these (each constructor is out of line and
// returns this); the base class is called cEvent after the script source's cEventList / cEvent (the
// list, cutscene.h). The subclass names are the vtable addresses because what each type is has not
// been established.

// Description of an event as built by the parser: the owning list, the time, then fields that
// depend on the type. SIZE 0x4c
class cSpline;
struct sEventDesc {
	sEventDesc* FUN_00480440(); // reset to the defaults of a shot event // PS2? sInitCinematicEvent::sInitCinematicEvent

	cEventList* m_list; // 0x00 (cutscene.h)
	float m_time;       // 0x04
	int m_unk0x08;      // 0x08
	int m_unk0x0c;      // 0x0c
	int m_unk0x10;      // 0x10
	int m_unk0x14;      // 0x14
	int m_unk0x18;      // 0x18
	float m_unk0x1c;    // 0x1c
	int m_unk0x20;      // 0x20
	Vector m_unk0x24;    // 0x24
	Vector m_unk0x30;    // 0x30
	Vector m_unk0x3c;    // 0x3c
	float m_unk0x48;    // 0x48
};

// Base of the events, vtable 0x53335c (slot 0 is pure).
// SIZE 0x10
// VTABLE: LEGORACERS2 0x53335c
class cEvent {
public:
	cEvent(int p_type, sEventDesc* p_desc) : m_type(p_type), m_time(p_desc->m_time), m_list(p_desc->m_list) {}

	virtual void Execute() = 0; // run
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Initialise() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Shutdown() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void Stretch(float p_scale) {}

	void FUN_inline_SetTime(float p_time) { m_time = p_time; }

	int m_type;        // 0x04
	float m_time;      // 0x08
	cEventList* m_list; // 0x0c
};

// Type 0.
// VTABLE: LEGORACERS2 0x53334c
class cSoundEvent : public cEvent {
public:
	cSoundEvent(sEventDesc* p_desc);
	void Execute();

	int m_unk0x10; // 0x10
};

// Type 1: a camera shot (the parser's "$shot"). Its state is the 0x5c bytes at +0x10.
// SIZE 0x7c
// VTABLE: LEGORACERS2 0x53336c
class cCinematicEvent : public cEvent {
public:
	cCinematicEvent(sEventDesc& p_desc);
	void Execute();
	void Initialise();
	void Shutdown();
	void Stretch(float p_scale);

	cAtomPhysics* MakePhysics(cObject* p_object);
	cEventBuffer* MakePath(cObject* p_a);

	sShotState m_shot; // 0x10
	unsigned int m_unk0x6c; // 0x6c
	unsigned int m_unk0x70; // 0x70
	int m_unk0x74;     // 0x74
	int m_unk0x78;     // 0x78
};

// Type 2.
// VTABLE: LEGORACERS2 0x53337c
class cTextBoxEvent : public cEvent {
public:
	cTextBoxEvent(sEventDesc& p_desc);
	void Execute();
	void Initialise();

	int m_unk0x10;   // 0x10
	String24 m_name;  // 0x14
	float m_unk0x2c; // 0x2c
};

// Type 3.
// VTABLE: LEGORACERS2 0x53338c
class cAnimationEvent : public cEvent {
public:
	cAnimationEvent(sEventDesc& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_unk0x10; // 0x10
	String24 m_name;         // 0x14
	float m_unk0x2c;        // 0x2c
	float m_unk0x30;        // 0x30
};

// Type 4.
// VTABLE: LEGORACERS2 0x53339c
class cExpressionEvent : public cEvent {
public:
	cExpressionEvent(sEventDesc& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_unk0x10; // 0x10
	int m_unk0x14;          // 0x14
	float m_unk0x18;        // 0x18
};

// Type 5.
// VTABLE: LEGORACERS2 0x5333ac
class cActorPositionEvent : public cEvent {
public:
	cActorPositionEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_unk0x10; // 0x10
	cEventObject* m_unk0x14; // 0x14
};

// Type 6.
// VTABLE: LEGORACERS2 0x5333bc
class cActorMotionEvent : public cEvent {
public:
	cActorMotionEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_unk0x10; // 0x10
	cSpline* m_unk0x14;     // 0x14
};

// Type 7.
// VTABLE: LEGORACERS2 0x5333cc
class cActorLinkEvent : public cEvent {
public:
	cActorLinkEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_unk0x10; // 0x10
	int m_unk0x14;          // 0x14
	Vector m_unk0x18;        // 0x18
};

// Type 8.
// VTABLE: LEGORACERS2 0x5333dc
class cEvent0x5333dc : public cEvent {
public:
	cEvent0x5333dc(sEventDesc& p_desc);
	void Execute();
};

// Type 9.
// VTABLE: LEGORACERS2 0x5333ec
class cScreenFadeEvent : public cEvent {
public:
	cScreenFadeEvent(sEventDesc* p_desc);
	void Execute();

	int m_unk0x10; // 0x10
};

// Type 10.
// VTABLE: LEGORACERS2 0x5333fc
class cCameraShakeEvent : public cEvent {
public:
	cCameraShakeEvent(sEventDesc& p_desc);
	void Execute();
};

// Type 0xc.
// VTABLE: LEGORACERS2 0x53340c
class cEvent0x53340c : public cEvent {
public:
	cEvent0x53340c(sEventDesc* p_desc);
	void Execute();

	cEventMobile* m_unk0x10; // 0x10
	float m_unk0x14;         // 0x14
};

// Type 0xe.
// VTABLE: LEGORACERS2 0x53341c
class cMobileMotionEvent : public cEvent {
public:
	cMobileMotionEvent(sEventDesc* p_desc);
	void Execute();
	void Stretch(float p_scale);

	int m_unk0x10;   // 0x10
	int m_unk0x14;   // 0x14
	int m_unk0x18;   // 0x18
	int m_unk0x1c;   // 0x1c
	float m_unk0x20; // 0x20
};

// Type 0xd.
// VTABLE: LEGORACERS2 0x53342c
class cMobilePositionEvent : public cEvent {
public:
	cMobilePositionEvent(sEventDesc* p_desc);
	void Execute();

	cGeneralMobile* m_unk0x10; // 0x10 the mobile moved (PS2 Execute: SetPosition / SetOrientation through its cMobilePhysics)
	cEventObject* m_unk0x14; // 0x14
};

// Type 0x11.
// VTABLE: LEGORACERS2 0x53343c
class cJibberEvent : public cEvent {
public:
	cJibberEvent(sEventDesc* p_desc);
	void Execute();

	int m_unk0x10; // 0x10
};

// Type 0x12.
// VTABLE: LEGORACERS2 0x53344c
class cRenderSleepEvent : public cEvent {
public:
	cRenderSleepEvent(sEventDesc* p_desc);
	void Execute();

	cEventMobile* m_unk0x10; // 0x10
	int m_unk0x14;           // 0x14
};

// Type 0xb.
// VTABLE: LEGORACERS2 0x53345c
class cSmokeEvent : public cEvent {
public:
	cSmokeEvent(sEventDesc* p_desc);
	void Execute();

	cEventObject* m_unk0x10; // 0x10
};

// Type 0x13.
// VTABLE: LEGORACERS2 0x53346c
class cEvent0x53346c : public cEvent {
public:
	cEvent0x53346c(sEventDesc& p_desc);
	void Execute();
};

// Type 0xf.
// VTABLE: LEGORACERS2 0x53347c
class cMobileFadeEvent : public cEvent {
public:
	cMobileFadeEvent(sEventDesc* p_desc);
	void Execute();

	cObject* m_unk0x10; // 0x10
	int m_unk0x14;      // 0x14
};

#endif // EVENT_H
