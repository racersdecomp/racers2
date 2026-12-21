#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Game Code/Game Control/Race Start.h"
#include "Engine/Core/maths.h"
#include "Game Code/Scripting/Script Parsing.h"
#include "Game Code/Scripting/Script Actor.h"
#include "Game Code/Cinematics/CinematicDirector.h"

#include <string.h>
#include "Game Code/Scripting/Scripted Event List.h"

// Unit 0x47ca60 - 0x47cc30. Static initialisers: 0x47ca60/0x47ca70 (2 pi, from maths.h),
// 0x47ca80/0x47ca90 (NoName), 0x47caa0/0x47cab0, 0x47cad0/0x47cae0, 0x47cb00/0x47cb10,
// 0x47cb30/0x47cb40. The keyword tables are initialised data.

// Name / value pair of the keyword tables (terminated by a null name). The table names are the PS2 ones
// (Script Key Value Pairs.cpp); the PS2 EffectTokens is the table read as tEventTableFade.
struct sKeyword {
	const char* m_name;
	int m_value;
};

// GLOBAL: LEGORACERS2 0x547ae0
sKeyword NPCTokens[] = {
	{"SPARKY", 0},
	{"PROF_VOLTAGE", 14},
	{"POSTMAN", 9},
	{"FIREMAN", 10},
	{"DOCTOR", 16},
	{"POLICEMAN", 11},
	{"NURSE", 17},
	{"FISHERMAN", 30},
	{"WORKMAN1", 12},
	{"WORKMAN2", 8},
	{"WORKMAN3", 13},
	{"LIGHTHOUSE_KEEPER", 18},
	{"BEACH_BABE1", 19},
	{"BEACH_BABE2", 20},
	{"BEACH_BABE3", 21},
	{"BEACH_DUDE", 22},
	{"GENERIC_MALE1", 23},
	{"GENERIC_MALE2", 24},
	{"GENERIC_MALE3", 25},
	{"GENERIC_FEMALE1", 26},
	{"GENERIC_FEMALE2", 27},
	{"GENERIC_FEMALE3", 28},
	{"COASTGUARD", 29},
	{"FOREMAN", 15},
	{"BB", 47},
	{"DOC", 48},
	{"VEGA", 49},
	{"ALTAIR", 50},
	{"RIGEL", 46},
	{"SCIENTIST", 51},
	{"ANTARIES", 52},
	{"SANISTER", 31},
	{"SLYBOOTS", 32},
	{"ACHU", 33},
	{"MORAT", 34},
	{"BUNGO", 35},
	{"ALEXIS", 36},
	{"MIKE", 37},
	{"BERG", 38},
	{"FROSTY", 39},
	{"CHILLY", 40},
	{"ROSS", 41},
	{"CRYSTAL", 42},
	{"COSMO", 43},
	{"SCOOTER", 44},
	{"ARCTIC_DOC", 45},
	{"ROCKET_RACER", 53},
	{"LIGHTOR", 54},
	{"WARRIOR", 55},
	{"GHOST", 56},
	{"CHILL", 57},
	{"DUSTER", 58},
	{"FREEZE", 59},
	{"SNAKE", 60},
	{"PLAYER", -1},
	{"PIPPIN", 2},
	{"THUNDER", 4},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547cb0
sKeyword PrimaryTokens[] = {
	{"$global", tEventKeywordGlobal},
	{"$time", tEventKeywordTime},
	{"$sound", tEventKeywordSound},
	{"$subtitle", tEventKeywordSubtitle},
	{"$actor", tEventKeywordActor},
	{"$cinematic", tEventKeywordCinematic},
	{"$shot", tEventKeywordShot},
	{"$zoom", tEventKeywordZoom},
	{"$length", tEventKeywordLength},
	{"$startrelative", tEventKeywordStartRelative},
	{"$endrelative", tEventKeywordEndRelative},
	{"$targetoffset", tEventKeywordTargetOffset},
	{"$carposition", tEventKeywordCarPosition},
	{"$figposition", tEventKeywordFigPosition},
	{"$trigger", tEventKeywordTrigger},
	{"DELAY", tEventKeywordDelay},
	{"ONCE", tEventKeywordOnce},
	{"$animation", tEventKeywordAnimation},
	{"$setactor", tEventKeywordSetActor},
	{"$setsound", tEventKeywordSetSound},
	{"$sample", tEventKeywordSample},
	{"$bindto", tEventKeywordBindTo},
	{"$looped", tEventKeywordLooped},
	{"$expression", tEventKeywordExpression},
	{"$name", tEventKeywordName},
	{"$position", tEventKeywordPosition},
	{"$motion", tEventKeywordMotion},
	{"$yesno", tEventKeywordYesNo},
	{"$savepositions", tEventKeywordSavePositions},
	{"$effect", tEventKeywordEffect},
	{"FADE", tEventKeywordFade},
	{"SHAKE", tEventKeywordShake},
	{"SMOKE", tEventKeywordSmoke},
	{"$story", tEventKeywordStory},
	{"$spinner", tEventKeywordSpinner},
	{"$tracking", tEventKeywordTracking},
	{"$linkto", tEventKeywordLinkTo},
	{"$mobile", tEventKeywordMobile},
	{"$jibber", tEventKeywordJibber},
	{"$nocancel", tEventKeywordNoCancel},
	{"$rendersleep", tEventKeywordRenderSleep},
	{"$sparkymenu", tEventKeywordSparkyMenu},
	{"$hotspot", tEventKeywordHotspot},
	{"$dontfade", tEventKeywordDontFade},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547e18
sKeyword ShotTokens[] = {
	{"FIXED_TARGET", tShotFixedStatic},
	{"FIXED_OBJECT", tShotFixedObject},
	{"FIXED_PATH", tShotFixedPath},
	{"OBJECT_STATIC", tShotObjectStatic},
	{"OBJECT_OBJECT", tShotObjectObject},
	{"OBJECT_PATH", tShotObjectPath},
	{"PATH_TARGET", tShotPathStatic},
	{"PATH_OBJECT", tShotPathObject},
	{"PATH_PATH", tShotPathPath},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547e68
sKeyword ZoomTokens[] = {
	{"DEFAULT_SIZE", tEventZoomDefaultSize},
	{"CUSTOM_SIZE", tEventZoomCustomSize},
	{"VALUE", tEventZoomValue},
	{"ZOOM_IN_HOLD", tEventZoomZoomInHold},
	{"ZOOM_IN", tEventZoomZoomIn},
	{"HOLD_ZOOM_OUT", tEventZoomHoldZoomOut},
	{"ZOOM_OUT", tEventZoomZoomOut},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547ea8
sKeyword ActorTokens[] = {
	{"PLAYER", 0},
	{"SPARKY", 1},
	{"BOSS_ALIEN", 3},
	{"BOSS_MECH", 2},
	{"BERG", 5},
	{"ROCKET_RACER", 4},
	{"SANISTER", 6},
	{"2ND_PLACE", 7},
	{"3RD_PLACE", 8},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547ef8
sKeyword ExpressionTokens[] = {
	{"HAPPY1", tExpressionHappy1},
	{"HAPPY2", tExpressionHappy2},
	{"SAD1", tExpressionSad1},
	{"SAD2", tExpressionSad2},
	{"ANGRY1", tExpressionAngry1},
	{"ANGRY2", tExpressionAngry2},
	{"SURPRISED1", tExpressionSurprised1},
	{"SURPRISED2", tExpressionSurprised2},
	{"TALK", tExpressionTalk},
	{"TALK_SAD", tExpressionTalkSad},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547f50
sKeyword StoryTokens[] = {
	{"INTRO", 0},
	{"PRE_TOWN_HALL", 1},
	{"TOWN_HALL", 2},
	{"WORKMAN_CHALLENGE", 3},
	{"POSTMAN_CHALLENGE", 4},
	{"FIREMAN_CHALLENGE", 5},
	{"POLICEMAN_CHALLENGE", 6},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547f90
sKeyword EffectTokens[] = {
	{"UP", 2},
	{"DOWN", 3},
	{"IDLE", 0},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547fb0
sKeyword JibberTokens[] = {
	{"NONE", 1},
	{"DEFAULT", 0},
	{"ANGRY", 2},
	{0, 0},
};

// FUNCTION: LEGORACERS2 0x47cb60
int cEventList::ValueForKey(int p_table)
{
	sKeyword* entry;

	switch (p_table) {
	case tEventTableSpeaker:
		entry = NPCTokens;
		break;
	case tEventTableShot:
		entry = ShotTokens;
		break;
	case tEventTableZoom:
		entry = ZoomTokens;
		break;
	case tEventTableExpression:
		entry = ExpressionTokens;
		break;
	case tEventTableActor:
		entry = ActorTokens;
		break;
	case tEventTableStory:
		entry = StoryTokens;
		break;
	case tEventTableFade:
		entry = EffectTokens;
		break;
	case tEventTableJibber:
		entry = JibberTokens;
		break;
	default:
		entry = PrimaryTokens;
		break;
	}

	while (entry->m_name) {
		if (strcmp(cEventList::m_Keyword, entry->m_name) == 0) {
			return entry->m_value;
		}

		entry++;
	}

	return -1;
}
