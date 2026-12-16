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

// cEvent::m_type, named after the subclass that passes it (16: class not identified). UNSURE-NAME
enum eEventType {
	tEventSound = 0,
	tEventCinematic = 1,
	tEventTextBox = 2,
	tEventAnimation = 3,
	tEventExpression = 4,
	tEventActorPosition = 5,
	tEventActorMotion = 6,
	tEventActorLink = 7,
	tEventYesNo = 8,
	tEventScreenFade = 9,
	tEventCameraShake = 10,
	tEventSmoke = 11,
	tEventSpinner = 12,
	tEventMobilePosition = 13,
	tEventMobileMotion = 14,
	tEventMobileFade = 15,
	tEventJibber = 17,
	tEventRenderSleep = 18,
	tEventSparkyMenu = 19
};

// A bit view of cObject::m_flags (only scripttrigger.cpp still uses it).
struct sFlagBits {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_bit4 : 1;
};

// Object with a position at +0x58 (the event list's actors).
class cEventObject : public cObject {
public:
	virtual int GetObjectSize() { return 0; }
	Vector m_pos; // 0x58
	Quaternion m_rot; // 0x64
};

// Unit 0x480360 - 0x481020: the event classes of the cinematic / animation script ("$shot", "$sound",
// "$trigger" ... in the script files under GAME DATA\SCRIPTS). The script parser (0x47c000 - 0x480360)
// fills in an sEventDesc on the stack and constructs one of these (each constructor is out of line and
// returns this); the base class is called cEvent after the script source's cEventList / cEvent (the
// list, cutscene.h). The subclass names are the PS2 ones.

// Description of an event as built by the parser: the owning list, the time, then fields that
// depend on the type. SIZE 0x4c
class cSpline;
struct sEventDesc {
	sEventDesc* SetCinematicDefaults(); // UNSURE-NAME; reset to the defaults of a shot event // PS2? sInitCinematicEvent::sInitCinematicEvent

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

	void SetTime(float p_time) { m_time = p_time; }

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

	int m_soundIndex; // 0x10 // UNSURE-NAME
};

// Type 1: a camera shot (the parser's "$shot"). Its state is the 0x5c bytes at +0x10, copied from
// cCinematicOperator::m_ClearShot (cinematicmanager.h).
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

	sCineEntry m_shot; // 0x10
	unsigned int m_firstObject; // 0x6c // UNSURE-NAME
	unsigned int m_secondObject; // 0x70 // UNSURE-NAME
	int m_ownsFirstPath;     // 0x74 // UNSURE-NAME
	int m_ownsSecond;     // 0x78 // UNSURE-NAME
};

// Type 2.
// VTABLE: LEGORACERS2 0x53337c
class cTextBoxEvent : public cEvent {
public:
	cTextBoxEvent(sEventDesc& p_desc);
	void Execute();
	void Initialise();

	int m_speaker;   // 0x10 // UNSURE-NAME
	String24 m_name;  // 0x14
	float m_duration; // 0x2c // UNSURE-NAME
};

// Type 3.
// VTABLE: LEGORACERS2 0x53338c
class cAnimationEvent : public cEvent {
public:
	cAnimationEvent(sEventDesc& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	String24 m_name;         // 0x14
	float m_duration;        // 0x2c // UNSURE-NAME
	float m_speed;        // 0x30 // UNSURE-NAME
};

// Type 4.
// VTABLE: LEGORACERS2 0x53339c
class cExpressionEvent : public cEvent {
public:
	cExpressionEvent(sEventDesc& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	int m_expression;          // 0x14 // UNSURE-NAME
	float m_length;        // 0x18 // UNSURE-NAME
};

// Type 5.
// VTABLE: LEGORACERS2 0x5333ac
class cActorPositionEvent : public cEvent {
public:
	cActorPositionEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cEventObject* m_marker; // 0x14 // UNSURE-NAME
};

// Type 6.
// VTABLE: LEGORACERS2 0x5333bc
class cActorMotionEvent : public cEvent {
public:
	cActorMotionEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cSpline* m_spline;     // 0x14 // UNSURE-NAME
};

// Type 7.
// VTABLE: LEGORACERS2 0x5333cc
class cActorLinkEvent : public cEvent {
public:
	cActorLinkEvent(sEventDesc& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cMobilePhysics* m_mobile;  // 0x14 // UNSURE-NAME
	Vector m_offset;        // 0x18 // UNSURE-NAME
};

// Type 8.
// VTABLE: LEGORACERS2 0x5333dc
class cYesNoEvent : public cEvent {
public:
	cYesNoEvent(sEventDesc& p_desc);
	void Execute();
};

// Type 9.
// VTABLE: LEGORACERS2 0x5333ec
class cScreenFadeEvent : public cEvent {
public:
	cScreenFadeEvent(sEventDesc* p_desc);
	void Execute();

	int m_fadeDirection; // 0x10 // UNSURE-NAME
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
class cSpinnerEvent : public cEvent {
public:
	cSpinnerEvent(sEventDesc* p_desc);
	void Execute();

	cSpinner* m_spinner; // 0x10 // UNSURE-NAME
	float m_speed;         // 0x14 // UNSURE-NAME
};

// Type 0xe.
// VTABLE: LEGORACERS2 0x53341c
class cMobileMotionEvent : public cEvent {
public:
	cMobileMotionEvent(sEventDesc* p_desc);
	void Execute();
	void Stretch(float p_scale);

	int m_linker;   // 0x10 // UNSURE-NAME
	cGeneralMobile* m_mobile; // 0x14 // UNSURE-NAME
	cSpline* m_spline;        // 0x18 // UNSURE-NAME
	int m_unk0x1c;   // 0x1c
	float m_duration; // 0x20 // UNSURE-NAME
};

// Type 0xd.
// VTABLE: LEGORACERS2 0x53342c
class cMobilePositionEvent : public cEvent {
public:
	cMobilePositionEvent(sEventDesc* p_desc);
	void Execute();

	cGeneralMobile* m_mobile; // 0x10 the mobile moved (PS2 Execute: SetPosition / SetOrientation through its cMobilePhysics) // UNSURE-NAME
	cEventObject* m_marker; // 0x14 // UNSURE-NAME
};

// Type 0x11.
// VTABLE: LEGORACERS2 0x53343c
class cJibberEvent : public cEvent {
public:
	cJibberEvent(sEventDesc* p_desc);
	void Execute();

	int m_jibber; // 0x10 // UNSURE-NAME
};

// Type 0x12.
// VTABLE: LEGORACERS2 0x53344c
class cRenderSleepEvent : public cEvent {
public:
	cRenderSleepEvent(sEventDesc* p_desc);
	void Execute();

	cObject* m_object; // 0x10 // UNSURE-NAME
	int m_renderSleep;           // 0x14 // UNSURE-NAME
};

// Type 0xb.
// VTABLE: LEGORACERS2 0x53345c
class cSmokeEvent : public cEvent {
public:
	cSmokeEvent(sEventDesc* p_desc);
	void Execute();

	cEventObject* m_marker; // 0x10 // UNSURE-NAME
};

// Type 0x13.
// VTABLE: LEGORACERS2 0x53346c
class cSparkyMenuEvent : public cEvent {
public:
	cSparkyMenuEvent(sEventDesc& p_desc);
	void Execute();
};

// Type 0xf.
// VTABLE: LEGORACERS2 0x53347c
class cMobileFadeEvent : public cEvent {
public:
	cMobileFadeEvent(sEventDesc* p_desc);
	void Execute();

	cObject* m_object; // 0x10 // UNSURE-NAME
	int m_fading;      // 0x14 // UNSURE-NAME
};

#endif // EVENT_H
