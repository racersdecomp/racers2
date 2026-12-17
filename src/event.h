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

// cScriptedEvent::m_type, named after the subclass that passes it (16: class not identified). UNSURE-NAME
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

// Script position markers ("$position" / "$carposition" / "$figposition" / "$smoke" name an object read for its
// position 0x58 and rotation 0x64): world objects of class cFoyerStartPos (foyer.h; game data: every
// $carposition marker and most of the others name one). UNSURE-TYPE: PS2 reads the members directly, no call
// names the class.
class cFoyerStartPos;

// Unit 0x480360 - 0x481020: the event classes of the cinematic / animation script ("$shot", "$sound",
// "$trigger" ... in the script files under GAME DATA\SCRIPTS). The script parser (0x47c000 - 0x480360)
// fills in an sInit*Event on the stack and constructs one of these (each constructor is out of line and
// returns this). The base class is the PS2 cScriptedEvent (LR2.MAP: __NewEvent(cScriptedEvent*), its
// Initialise / Shutdown / Stretch); the subclass names are the PS2 ones.

// Descriptions of the events as built by the parser (eventlist.cpp), one per event type. The names are the PS2
// ones (constructor signatures in the PS2 map: every event constructor takes its sInit*Event by reference; no
// DWARF layouts, so the members are ours, UNSURE-NAME, from the constructors' reads). Yes/no, camera shake and
// sparky menu events take the bare head sInitScriptedEvent.
class cSpline;
class cGeneralMobile;
class cMobilePhysics;
class cScriptActor;

// SIZE 0x8
struct sInitScriptedEvent {
	cEventList* m_list; // 0x00 (cutscene.h)
	float m_time;       // 0x04
};

// SIZE 0xc
struct sInitSoundEvent : public sInitScriptedEvent {
	int m_soundIndex; // 0x08 index into the list's sounds
};

// A camera shot ("$cinematic"); the constructor (out of line) fills in the defaults.
// SIZE 0x4c
struct sInitCinematicEvent : public sInitScriptedEvent {
	sInitCinematicEvent();

	int m_kind;          // 0x08 eShotKind
	int m_zoomMode;      // 0x0c eEventZoom
	float m_zoomValue;   // 0x10
	int m_firstObject;   // 0x14 actor index (< 0xc) or object pointer
	int m_secondObject;  // 0x18 actor index (< 0xc) or object pointer
	float m_maxDuration; // 0x1c
	int m_startMode;     // 0x20 eShotStart
	Vector m_startOffset; // 0x24
	Vector m_endOffset;  // 0x30
	Vector m_offset;     // 0x3c
	float m_trackingRate; // 0x48
};

// SIZE 0x28
struct sInitTextBoxEvent : public sInitScriptedEvent {
	int m_speaker;    // 0x08 eNPCType
	String24 m_name;  // 0x0c text id
	float m_duration; // 0x24
};

// SIZE 0x2c
struct sInitAnimationEvent : public sInitScriptedEvent {
	cScriptActor* m_actor; // 0x08
	String24 m_name;       // 0x0c animation
	float m_duration;      // 0x24
	float m_speed;         // 0x28
};

// SIZE 0x14
struct sInitExpressionEvent : public sInitScriptedEvent {
	cScriptActor* m_actor; // 0x08
	int m_expression;      // 0x0c
	float m_length;        // 0x10
};

// SIZE 0x10
struct sInitActorPositionEvent : public sInitScriptedEvent {
	cScriptActor* m_actor;   // 0x08
	cFoyerStartPos* m_marker;  // 0x0c
};

// SIZE 0x10
struct sInitActorMotionEvent : public sInitScriptedEvent {
	cScriptActor* m_actor; // 0x08
	cSpline* m_spline;     // 0x0c
};

// SIZE 0x1c
struct sInitActorLinkEvent : public sInitScriptedEvent {
	cScriptActor* m_actor;    // 0x08
	cMobilePhysics* m_mobile; // 0x0c
	Vector m_offset;          // 0x10
};

// SIZE 0xc
struct sInitScreenFadeEvent : public sInitScriptedEvent {
	int m_fadeDirection; // 0x08 (fade table: idle / up / down)
};

// SIZE 0x10
struct sInitSpinnerEvent : public sInitScriptedEvent {
	cSpinner* m_spinner; // 0x08
	float m_speed;       // 0x0c
};

// SIZE 0x1c
struct sInitMobileMotionEvent : public sInitScriptedEvent {
	int m_linker;             // 0x08 overlay (spline linker) index
	cGeneralMobile* m_mobile; // 0x0c
	cSpline* m_spline;        // 0x10
	int m_flag;               // 0x14 StartMotion's flag
	float m_duration;         // 0x18
};

// SIZE 0x10
struct sInitMobilePositionEvent : public sInitScriptedEvent {
	cGeneralMobile* m_mobile; // 0x08
	cFoyerStartPos* m_marker;   // 0x0c
};

// SIZE 0xc
struct sInitJibberEvent : public sInitScriptedEvent {
	int m_jibber; // 0x08 (jibber table)
};

// SIZE 0x10
struct sInitRenderSleepEvent : public sInitScriptedEvent {
	cObject* m_object;  // 0x08
	int m_renderSleep;  // 0x0c
};

// SIZE 0xc
struct sInitSmokeEvent : public sInitScriptedEvent {
	cFoyerStartPos* m_marker; // 0x08
};

// SIZE 0x10
struct sInitMobileFadeEvent : public sInitScriptedEvent {
	cObject* m_object; // 0x08
	int m_fading;      // 0x0c
};

// Base of the events, vtable 0x53335c (slot 0 is pure).
// SIZE 0x10
// VTABLE: LEGORACERS2 0x53335c
class cScriptedEvent {
public:
	cScriptedEvent(int p_type, sInitScriptedEvent& p_desc) : m_type(p_type), m_time(p_desc.m_time), m_list(p_desc.m_list) {}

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
class cSoundEvent : public cScriptedEvent {
public:
	cSoundEvent(sInitSoundEvent& p_desc);
	void Execute();

	int m_soundIndex; // 0x10 // UNSURE-NAME
};

// Type 1: a camera shot (the parser's "$shot"). Its state is the 0x5c bytes at +0x10, copied from
// cCinematicOperator::m_ClearShot (cinematicmanager.h).
// SIZE 0x7c
// VTABLE: LEGORACERS2 0x53336c
class cCinematicEvent : public cScriptedEvent {
public:
	cCinematicEvent(sInitCinematicEvent& p_desc);
	void Execute();
	void Initialise();
	void Shutdown();
	void Stretch(float p_scale);

	cAtomPhysics* MakePhysics(cObject* p_object);
	cEventBuffer* MakePath(cObject* p_a);

	sCinematicShot m_shot; // 0x10
	unsigned int m_firstObject; // 0x6c // UNSURE-NAME
	unsigned int m_secondObject; // 0x70 // UNSURE-NAME
	int m_ownsFirstPath;     // 0x74 // UNSURE-NAME
	int m_ownsSecond;     // 0x78 // UNSURE-NAME
};

// Type 2.
// VTABLE: LEGORACERS2 0x53337c
class cTextBoxEvent : public cScriptedEvent {
public:
	cTextBoxEvent(sInitTextBoxEvent& p_desc);
	void Execute();
	void Initialise();

	int m_speaker;   // 0x10 // UNSURE-NAME
	String24 m_name;  // 0x14
	float m_duration; // 0x2c // UNSURE-NAME
};

// Type 3.
// VTABLE: LEGORACERS2 0x53338c
class cAnimationEvent : public cScriptedEvent {
public:
	cAnimationEvent(sInitAnimationEvent& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	String24 m_name;         // 0x14
	float m_duration;        // 0x2c // UNSURE-NAME
	float m_speed;        // 0x30 // UNSURE-NAME
};

// Type 4.
// VTABLE: LEGORACERS2 0x53339c
class cExpressionEvent : public cScriptedEvent {
public:
	cExpressionEvent(sInitExpressionEvent& p_desc);
	void Execute();
	void Stretch(float p_scale);

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	int m_expression;          // 0x14 // UNSURE-NAME
	float m_length;        // 0x18 // UNSURE-NAME
};

// Type 5.
// VTABLE: LEGORACERS2 0x5333ac
class cActorPositionEvent : public cScriptedEvent {
public:
	cActorPositionEvent(sInitActorPositionEvent& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cFoyerStartPos* m_marker; // 0x14 // UNSURE-NAME
};

// Type 6.
// VTABLE: LEGORACERS2 0x5333bc
class cActorMotionEvent : public cScriptedEvent {
public:
	cActorMotionEvent(sInitActorMotionEvent& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cSpline* m_spline;     // 0x14 // UNSURE-NAME
};

// Type 7.
// VTABLE: LEGORACERS2 0x5333cc
class cActorLinkEvent : public cScriptedEvent {
public:
	cActorLinkEvent(sInitActorLinkEvent& p_desc);
	void Execute();

	cEventActor* m_actor; // 0x10 // UNSURE-NAME
	cMobilePhysics* m_mobile;  // 0x14 // UNSURE-NAME
	Vector m_offset;        // 0x18 // UNSURE-NAME
};

// Type 8.
// VTABLE: LEGORACERS2 0x5333dc
class cYesNoEvent : public cScriptedEvent {
public:
	cYesNoEvent(sInitScriptedEvent& p_desc);
	void Execute();
};

// Type 9.
// VTABLE: LEGORACERS2 0x5333ec
class cScreenFadeEvent : public cScriptedEvent {
public:
	cScreenFadeEvent(sInitScreenFadeEvent& p_desc);
	void Execute();

	int m_fadeDirection; // 0x10 // UNSURE-NAME
};

// Type 10.
// VTABLE: LEGORACERS2 0x5333fc
class cCameraShakeEvent : public cScriptedEvent {
public:
	cCameraShakeEvent(sInitScriptedEvent& p_desc);
	void Execute();
};

// Type 0xc.
// VTABLE: LEGORACERS2 0x53340c
class cSpinnerEvent : public cScriptedEvent {
public:
	cSpinnerEvent(sInitSpinnerEvent& p_desc);
	void Execute();

	cSpinner* m_spinner; // 0x10 // UNSURE-NAME
	float m_speed;         // 0x14 // UNSURE-NAME
};

// Type 0xe.
// VTABLE: LEGORACERS2 0x53341c
class cMobileMotionEvent : public cScriptedEvent {
public:
	cMobileMotionEvent(sInitMobileMotionEvent& p_desc);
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
class cMobilePositionEvent : public cScriptedEvent {
public:
	cMobilePositionEvent(sInitMobilePositionEvent& p_desc);
	void Execute();

	cGeneralMobile* m_mobile; // 0x10 the mobile moved (PS2 Execute: SetPosition / SetOrientation through its cMobilePhysics) // UNSURE-NAME
	cFoyerStartPos* m_marker; // 0x14 // UNSURE-NAME
};

// Type 0x11.
// VTABLE: LEGORACERS2 0x53343c
class cJibberEvent : public cScriptedEvent {
public:
	cJibberEvent(sInitJibberEvent& p_desc);
	void Execute();

	int m_jibber; // 0x10 // UNSURE-NAME
};

// Type 0x12.
// VTABLE: LEGORACERS2 0x53344c
class cRenderSleepEvent : public cScriptedEvent {
public:
	cRenderSleepEvent(sInitRenderSleepEvent& p_desc);
	void Execute();

	cObject* m_object; // 0x10 // UNSURE-NAME
	int m_renderSleep;           // 0x14 // UNSURE-NAME
};

// Type 0xb.
// VTABLE: LEGORACERS2 0x53345c
class cSmokeEvent : public cScriptedEvent {
public:
	cSmokeEvent(sInitSmokeEvent& p_desc);
	void Execute();

	cFoyerStartPos* m_marker; // 0x10 // UNSURE-NAME
};

// Type 0x13.
// VTABLE: LEGORACERS2 0x53346c
class cSparkyMenuEvent : public cScriptedEvent {
public:
	cSparkyMenuEvent(sInitScriptedEvent& p_desc);
	void Execute();
};

// Type 0xf.
// VTABLE: LEGORACERS2 0x53347c
class cMobileFadeEvent : public cScriptedEvent {
public:
	cMobileFadeEvent(sInitMobileFadeEvent& p_desc);
	void Execute();

	cObject* m_object; // 0x10 // UNSURE-NAME
	int m_fading;      // 0x14 // UNSURE-NAME
};

#endif // EVENT_H
