#ifndef EVENTLIST_H
#define EVENTLIST_H

#include "Game Code/Scripting/Scripted Events.h"

class cObject;

// Units 0x47ca60 - 0x47cc30 (the keyword lookup ValueForKey) and 0x47cc30 - 0x47e130 (the rest):
// a reader for the cut-scene / cinematic script format ("$end", "$animation", "$actor", ...) that
// builds a list of events. The string "cEventList::Build" names the class. All other names are
// guesses.

class cEventList;

// Tokenizer (0x45de20, not in these units): reads the next token at *p_cursor into p_out.

// Reader state, shared by the functions of both units.


// cScriptedEvent and the sInit*Event descriptions are the event unit's (Scripted Events.h).

// Keyword tables of the script reader (Script Key Value Pairs.cpp). The enumerator names come from the keyword strings of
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

// An actor of the script is a cScriptActor (Script Actor.h, 0x94 bytes).
class cScriptActor;

// One sound of the script: sCutsceneSlot (Scripted Event List.h).

// The description handed to the sound manager (slot 0x34) by KeywordSetSound is sInitSoundEffect (PC Sound Engine.h).

// The parser fills in one sInit*Event per event and constructs the event (Scripted Events.h; constructors at
// 0x480400 - 0x480fd0).

// The sound manager interface used by KeywordSetSound (see cPS2SoundInterface in stubs.h).

// The reader is cEventList itself (Scripted Event List.h): the parser methods (units 0x47ca60 and 0x47cc30)
// are declared there with the object's own.


#endif // EVENTLIST_H
