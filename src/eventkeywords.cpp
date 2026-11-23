#include "speedconv.h"
#include "maths.h"
#include "eventlist.h"

#include <string.h>

// Unit 0x47ca60 - 0x47cc30. Static initialisers: 0x47ca60/0x47ca70 (2 pi, from maths.h),
// 0x47ca80/0x47ca90 (g_noName), 0x47caa0/0x47cab0, 0x47cad0/0x47cae0, 0x47cb00/0x47cb10,
// 0x47cb30/0x47cb40. The keyword tables are initialised data.

// GLOBAL: LEGORACERS2 0x572b78
String24 g_unk0x572b78 = String24("noname");

// GLOBAL: LEGORACERS2 0x547ad8
float g_unk0x547ad8 = 0.5f;

// GLOBAL: LEGORACERS2 0x572b64
float g_unk0x572b64 = 1.0f / g_unk0x547ad8;

// GLOBAL: LEGORACERS2 0x5331c8
const float g_unk0x5331c8 = 0.25f;

// GLOBAL: LEGORACERS2 0x572b6c
float g_unk0x572b6c = 1.0f / g_unk0x5331c8;

// GLOBAL: LEGORACERS2 0x5331cc
const float g_unk0x5331cc = 0.8f;

// GLOBAL: LEGORACERS2 0x572b68
float g_unk0x572b68 = g_unk0x5331cc * 3.0f - g_unk0x5331cc;

// GLOBAL: LEGORACERS2 0x5331d0
const float g_unk0x5331d0 = 0.25f;

// GLOBAL: LEGORACERS2 0x572b60
float g_unk0x572b60 = 1.0f / g_unk0x5331d0;

// Name / value pair of the keyword tables (terminated by a null name).
struct sKeyword {
	const char* m_name;
	int m_value;
};

// GLOBAL: LEGORACERS2 0x547ae0
sKeyword g_unk0x547ae0[] = {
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
sKeyword g_unk0x547cb0[] = {
	{"$global", 0},
	{"$time", 1},
	{"$sound", 2},
	{"$subtitle", 3},
	{"$actor", 4},
	{"$cinematic", 5},
	{"$shot", 6},
	{"$zoom", 7},
	{"$length", 8},
	{"$startrelative", 11},
	{"$endrelative", 12},
	{"$targetoffset", 13},
	{"$carposition", 9},
	{"$figposition", 10},
	{"$trigger", 14},
	{"DELAY", 16},
	{"ONCE", 15},
	{"$animation", 18},
	{"$setactor", 17},
	{"$setsound", 19},
	{"$sample", 20},
	{"$bindto", 22},
	{"$looped", 21},
	{"$expression", 23},
	{"$name", 24},
	{"$position", 25},
	{"$motion", 26},
	{"$yesno", 27},
	{"$savepositions", 28},
	{"$effect", 29},
	{"FADE", 30},
	{"SHAKE", 31},
	{"SMOKE", 32},
	{"$story", 33},
	{"$spinner", 34},
	{"$tracking", 35},
	{"$linkto", 36},
	{"$mobile", 37},
	{"$jibber", 38},
	{"$nocancel", 39},
	{"$rendersleep", 40},
	{"$sparkymenu", 41},
	{"$hotspot", 42},
	{"$dontfade", 43},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547e18
sKeyword g_unk0x547e18[] = {
	{"FIXED_TARGET", 1},
	{"FIXED_OBJECT", 2},
	{"FIXED_PATH", 3},
	{"OBJECT_STATIC", 4},
	{"OBJECT_OBJECT", 5},
	{"OBJECT_PATH", 6},
	{"PATH_TARGET", 7},
	{"PATH_OBJECT", 8},
	{"PATH_PATH", 9},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547e68
sKeyword g_unk0x547e68[] = {
	{"DEFAULT_SIZE", 7},
	{"CUSTOM_SIZE", 8},
	{"VALUE", 6},
	{"ZOOM_IN_HOLD", 2},
	{"ZOOM_IN", 3},
	{"HOLD_ZOOM_OUT", 4},
	{"ZOOM_OUT", 5},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547ea8
sKeyword g_unk0x547ea8[] = {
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
sKeyword g_unk0x547ef8[] = {
	{"HAPPY1", 0},
	{"HAPPY2", 1},
	{"SAD1", 2},
	{"SAD2", 3},
	{"ANGRY1", 4},
	{"ANGRY2", 5},
	{"SURPRISED1", 6},
	{"SURPRISED2", 7},
	{"TALK", 8},
	{"TALK_SAD", 9},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547f50
sKeyword g_unk0x547f50[] = {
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
sKeyword g_unk0x547f90[] = {
	{"UP", 2},
	{"DOWN", 3},
	{"IDLE", 0},
	{0, 0},
};

// GLOBAL: LEGORACERS2 0x547fb0
sKeyword g_unk0x547fb0[] = {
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
	case 0:
		entry = g_unk0x547ae0;
		break;
	case 3:
		entry = g_unk0x547e18;
		break;
	case 2:
		entry = g_unk0x547e68;
		break;
	case 4:
		entry = g_unk0x547ef8;
		break;
	case 5:
		entry = g_unk0x547ea8;
		break;
	case 6:
		entry = g_unk0x547f50;
		break;
	case 7:
		entry = g_unk0x547f90;
		break;
	case 8:
		entry = g_unk0x547fb0;
		break;
	default:
		entry = g_unk0x547cb0;
		break;
	}

	while (entry->m_name) {
		if (strcmp(g_unk0x572f28, entry->m_name) == 0) {
			return entry->m_value;
		}

		entry++;
	}

	return -1;
}
