#ifndef EVENTLIST_H
#define EVENTLIST_H

#include "event.h"

class cObject;

// Units 0x47ca60 - 0x47cc30 (the keyword lookup ValueForKey) and 0x47cc30 - 0x47e130 (the rest):
// a reader for the cut-scene / cinematic script format ("$end", "$animation", "$actor", ...) that
// builds a list of events. The string "cEventList::Build" names the class. All other names are
// guesses.

class cEventList;

// Tokenizer (0x45de20, not in these units): reads the next token at *p_cursor into p_out.

// Reader state, shared by the functions of both units.

// FUN_inline_Abs (absolute value through the sign bit): model.h.

// cEvent and the full sEventDesc (0x4c) are the event unit's (event.h).

// Keyword tables of the script reader (eventkeywords.cpp). The enumerator names come from the keyword strings of
// the tables (UNSURE-NAME: ours). ValueForKey / GetValue take the table selector, the others are the values.
enum eEventTable {
	tEventTableSpeaker,    // character names of $subtitle
	tEventTableKeyword,    // the "$..." keywords
	tEventTableZoom,       // ZOOM_IN, HOLD_ZOOM_OUT, ...
	tEventTableShot,       // FIXED_TARGET, OBJECT_STATIC, PATH_PATH, ...
	tEventTableExpression, // HAPPY1, SAD1, TALK, ...
	tEventTableActor,      // PLAYER, SPARKY, BOSS_ALIEN, ...
	tEventTableStory,      // INTRO, TOWN_HALL, WORKMAN_CHALLENGE, ...
	tEventTableFade,       // IDLE, UP, DOWN
	tEventTableJibber      // DEFAULT, NONE, ANGRY
};

enum eEventKeyword {
	tEventKeywordGlobal, tEventKeywordTime, tEventKeywordSound, tEventKeywordSubtitle, tEventKeywordActor,
	tEventKeywordCinematic, tEventKeywordShot, tEventKeywordZoom, tEventKeywordLength, tEventKeywordCarPosition,
	tEventKeywordFigPosition, tEventKeywordStartRelative, tEventKeywordEndRelative, tEventKeywordTargetOffset,
	tEventKeywordTrigger, tEventKeywordOnce, tEventKeywordDelay, tEventKeywordSetActor, tEventKeywordAnimation,
	tEventKeywordSetSound, tEventKeywordSample, tEventKeywordLooped, tEventKeywordBindTo, tEventKeywordExpression,
	tEventKeywordName, tEventKeywordPosition, tEventKeywordMotion, tEventKeywordYesNo, tEventKeywordSavePositions,
	tEventKeywordEffect, tEventKeywordFade, tEventKeywordShake, tEventKeywordSmoke, tEventKeywordStory,
	tEventKeywordSpinner, tEventKeywordTracking, tEventKeywordLinkTo, tEventKeywordMobile, tEventKeywordJibber,
	tEventKeywordNoCancel, tEventKeywordRenderSleep, tEventKeywordSparkyMenu, tEventKeywordHotspot,
	tEventKeywordDontFade
};

enum eEventZoom { // table tEventTableZoom
	tEventZoomZoomInHold = 2, tEventZoomZoomIn, tEventZoomHoldZoomOut, tEventZoomZoomOut, tEventZoomValue,
	tEventZoomDefaultSize, tEventZoomCustomSize
};

// Common head of the event descriptions that the event constructors take.
struct sEventDescHead {
	cEventList* m_list; // 0x00
	float m_time;       // 0x04
};

// An actor of the script is a cScriptActor (camerarig.h, 0x94 bytes).
class cScriptActor;

// One sound of the script: sCutsceneSlot (cutscene.h).

// The description handed to the sound manager (slot 0x34) by KeywordSetSound is sInitSoundEffect (soundmanager.h).

// Event classes constructed by the parser (constructors at 0x480400 - 0x480fd0, not in these
// units). Placeholders with the right sizes.
struct sDesc0x480400 : sEventDescHead {
	int m_index; // 0x08
};
typedef cSoundEvent cEvent0x480400; // ctor 0x480400 (event.h)

struct sDesc0x480440 : sEventDescHead {
	// 0x480440 (sEventDesc::SetCinematicDefaults) fills in the defaults. // PS2? sInitCinematicEvent::sInitCinematicEvent
	int m_unk0x08;        // 0x08
	int m_unk0x0c;        // 0x0c
	float m_unk0x10;      // 0x10
	int m_unk0x14;        // 0x14
	int m_unk0x18;        // 0x18
	float m_unk0x1c;      // 0x1c
	int m_unk0x20;        // 0x20
	Vector m_unk0x24;      // 0x24
	Vector m_unk0x30;      // 0x30
	Vector m_unk0x3c;      // 0x3c
	float m_unk0x48;      // 0x48
};
typedef cCinematicEvent cEvent0x480480; // ctor 0x480480 (event.h)

struct sDesc0x480880 : sEventDescHead {
	int m_unk0x08;     // 0x08
	String24 m_name;    // 0x0c
	float m_unk0x24;   // 0x24
};
typedef cTextBoxEvent cEvent0x480880; // ctor 0x480880 (event.h)

struct sDesc0x4809e0 : sEventDescHead {
	cScriptActor* m_actor; // 0x08
	String24 m_anim;       // 0x0c
	float m_unk0x24;      // 0x24
	float m_unk0x28;      // 0x28
};
typedef cAnimationEvent cEvent0x4809e0; // ctor 0x4809e0 (event.h)

struct sDesc0x480a70 : sEventDescHead {
	cScriptActor* m_actor; // 0x08
	int m_unk0x0c;        // 0x0c
	float m_unk0x10;      // 0x10
};
typedef cExpressionEvent cEvent0x480a70; // ctor 0x480a70 (event.h)

struct sDesc0x480ae0 : sEventDescHead {
	cScriptActor* m_actor; // 0x08
	cObject* m_obj;       // 0x0c
};
typedef cActorPositionEvent cEvent0x480ae0; // ctor 0x480ae0 (event.h)

typedef cActorMotionEvent cEvent0x480b50; // ctor 0x480b50 (event.h)

struct sDesc0x480ba0 : sEventDescHead {
	cScriptActor* m_actor; // 0x08
	Vector* m_pos;         // 0x0c
	Vector m_unk0x10;      // 0x10
};
typedef cActorLinkEvent cEvent0x480ba0; // ctor 0x480ba0 (event.h)

struct sDesc0x480c10 : sEventDescHead {};
typedef cYesNoEvent cEvent0x480c10; // ctor 0x480c10 (event.h)

struct sDesc0x480c50 : sEventDescHead {
	int m_unk0x08; // 0x08
};
typedef cScreenFadeEvent cEvent0x480c50; // ctor 0x480c50 (event.h)

typedef cCameraShakeEvent cEvent0x480ca0; // ctor 0x480ca0 (event.h)

struct sDesc0x480cf0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	float m_unk0x0c; // 0x0c
};
typedef cSpinnerEvent cEvent0x480cf0; // ctor 0x480cf0 (event.h)

struct sDesc0x480d40 : sEventDescHead {
	int m_unk0x08;     // 0x08
	cObject* m_obj;    // 0x0c
	cObject* m_obj2;   // 0x10
	int m_unk0x14;     // 0x14
	float m_unk0x18;   // 0x18
};
typedef cMobileMotionEvent cEvent0x480d40; // ctor 0x480d40 (event.h)

struct sDesc0x480dc0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	cObject* m_obj2; // 0x0c
};
typedef cMobilePositionEvent cEvent0x480dc0; // ctor 0x480dc0 (event.h)

struct sDesc0x480e50 : sEventDescHead {
	int m_unk0x08; // 0x08
};
typedef cJibberEvent cEvent0x480e50; // ctor 0x480e50 (event.h)

struct sDesc0x480e90 : sEventDescHead {
	cObject* m_obj;  // 0x08
	int m_unk0x0c;   // 0x0c
};
typedef cRenderSleepEvent cEvent0x480e90; // ctor 0x480e90 (event.h)

typedef cSmokeEvent cEvent0x480f40; // ctor 0x480f40 (event.h)

typedef cSparkyMenuEvent cEvent0x480f90; // ctor 0x480f90 (event.h)

struct sDesc0x480fd0 : sEventDescHead {
	cObject* m_obj;  // 0x08
	int m_unk0x0c;   // 0x0c
};
typedef cMobileFadeEvent cEvent0x480fd0; // ctor 0x480fd0 (event.h)

// The sound manager interface used by KeywordSetSound (see cPS2SoundInterface in stubs.h).

// The reader is cEventList itself (cutscene.h): the parser methods (units 0x47ca60 and 0x47cc30)
// are declared there with the object's own.


#endif // EVENTLIST_H
