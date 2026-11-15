#ifndef STARTLIGHTS_H
#define STARTLIGHTS_H

#include "gmglobals.h"
#include "gameprogress.h"

#include "camera.h"
#include "model.h"
#include "particlepool.h"
#include "name.h"
#include "light.h"
#include "soundmanager.h"
#include "soundmanager.h"
#include "posobject.h"
#include "terrain.h"

// Race start position (a position and a rotation). The description's rotation is copied inline.
// SIZE 0x74
// VTABLE: LEGORACERS2 0x52f7f4
class cRaceStartPos : public cPosObject {
public:
	cRaceStartPos(sObjectDesc* p_desc) : cPosObject(p_desc), m_rot(p_desc->m_placement.m_rot) {}

	// FUNCTION: LEGORACERS2 0x40ed50
	virtual int VTable0x50() { return sizeof(*this); }

	sQuat m_rot; // 0x64
};

// VTABLE: LEGORACERS2 0x52f7e4
class cRaceStartPosFactory : public cObjectFactory {
public:
	cRaceStartPosFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

class cStartLights;

// A sound voice (soundmanager.h).
typedef cSoundVoice cStartLightsVoice;

// The car the lights are for: a cObject whose +0x54 part is the body and whose +0x168 is its position.
class cStartLightsCar : public cObject {
public:
	char m_unk0x58[0x168 - 0x58]; // 0x58
	sVec3 m_unk0x168;             // 0x168
};

// The race manager's cars (0x554474 +0x64): the one the camera follows is m_cars[m_index].
struct sStartLightsCars {
	char m_unk0x00[0x68];        // 0x00
	cStartLightsCar* m_cars[51]; // 0x68
	int m_index;                 // 0x134
};

// The six particle nodes that make up the lights of a cStartLights; embedded at 0x5c in it and
// built inline by its constructor. The name is a guess.
// SIZE 0x30
// VTABLE: LEGORACERS2 0x52f900
class cStartLightSet {
public:
	cStartLightSet(cStartLights* p_owner) : m_count(0), m_unk0x20(0), m_flag(0), m_owner(p_owner)
	{
		for (int i = 0; i < 6; i++) {
			m_nodes[i] = 0;
		}
	}

	virtual void FUN_0040ed60(); // 0x00: take the six nodes from the pool
	virtual int FUN_0040edb0();  // 0x04: set the colour from m_unk0x28 and the owner's state
	virtual void FUN_0040ef50(); // 0x08: draw the first node if it is in view
	virtual void FUN_0040f010(int p_unused); // 0x0c: draw the nodes
	virtual void FUN_0040f0a0(); // 0x10: give the nodes back

	void FUN_0040f0e0();         // not virtual: place the six lights around the car

	sUnk0x67a318Node* m_nodes[6]; // 0x04
	int m_count;                  // 0x1c
	int m_unk0x20;                // 0x20
	int m_flag;                   // 0x24
	float m_unk0x28;              // 0x28
	cStartLights* m_owner;        // 0x2c
};

// The light source the start lights create (0xb0 bytes, vtable 0x52f914) is a cPointLight (light.h).
typedef cPointLight cStartLightSource;

// The countdown lights of the race start.
// SIZE 0xb8
// VTABLE: LEGORACERS2 0x52f8ac
class cStartLights : public cObject {
public:
	cStartLights(sObjectDesc* p_desc);
	~cStartLights();

	void FUN_004a2f10();        // 0x40f3d0
	int VTable0x18(float p_time); // 0x40fdd0
	void FUN_004a2fe0();        // 0x40f790
	void FUN_00410330();        // vtable+0x30 (0x410330)
	// FUNCTION: LEGORACERS2 0x40f390
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_00410040();
	void FUN_00410090(int p_which, int p_unused);
	float FUN_00410280();
	void FUN_0040fb70();
	void FUN_0040fbc0(int p_a);
	void FUN_0040f7e0();          // creates the two sounds ("321" and "Go")

	cStartLightsCar* m_unk0x58;     // 0x58 the car
	cStartLightSet m_lights;        // 0x5c
	sUnk0x4c06d0* m_unk0x8c[3];     // 0x8c the materials "LIGHT1" - "LIGHT3"
	int m_unk0x98;                  // 0x98 state, -1 = none
	float m_unk0x9c;                // 0x9c
	cStartLightsVoice* m_unk0xa0;   // 0xa0
	cStartLightsVoice* m_unk0xa4;   // 0xa4
	int m_unk0xa8;                  // 0xa8
	cStartLightSource* m_unk0xac;   // 0xac light source
	int m_unk0xb0;                  // 0xb0 texture handle
	float m_unk0xb4;                // 0xb4
};

// sObjectDescHeader: objectlist.h.

// The global at 0x53e3c0 (game / mode settings): terrain.h's sGameState (sUnk0x53e3c0).

// The global at 0x554474 (only the field at 0x60 is used here).
// The record at +0x70 of the Race Manager (a state at 0x6c; w/g15).
struct sUnk0x554474Sub0x70 {
	char m_unk0x00[0x6c];
	int m_unk0x6c; // 0x6c
};

struct sUnk0x554474 {
	void FUN_0040e8e0(int p_a); // (gamenet.cpp)
	void FUN_0040e970(int p_a);

	char m_unk0x00[0x58]; // 0x00
	int m_state;          // 0x58 (pausescreen.cpp, attractmode.cpp)
	char m_unk0x5c[0x04]; // 0x5c
	int m_unk0x60;        // 0x60
	class cCheckPointSupervisor* m_unk0x64; // 0x64 (hud.cpp)
	int m_unk0x68;                          // 0x68
	struct sHudRaceMode* m_unk0x6c;          // 0x6c (hud.h)
	sUnk0x554474Sub0x70* m_unk0x70; // 0x70 (w/g15)
};


int FUN_004b4a60(const char* p_switch);
int FUN_004b4a80(const char* p_switch, char* p_value, int p_size);
class cCutscene;
cCutscene* FUN_0047f990(const char* p_name); // (cutscene.h)
// The global at 0x554484 is the saved game cSaveGame (gameprogress.h; awarddisplay.cpp reads its
// unlock sets at +0x1df4 / +0x1dfc).
void FUN_004107c0();
int FUN_00410810();

// Runs the countdown of the race start ("Start Lights Manager"); owns the cStartLights.
// SIZE 0x68
// VTABLE: LEGORACERS2 0x52f964
class cStartLightsManager : public cObject {
public:
	cStartLightsManager(sObjectDesc* p_desc);
	~cStartLightsManager();

	void FUN_004a2f10();           // 0x4103c0
	int VTable0x18(float p_time);  // 0x4104a0
	void FUN_004a2fe0();           // 0x410470
	// FUNCTION: LEGORACERS2 0x410380
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004107b0();

	int m_state;           // 0x58
	float m_time;          // 0x5c
	cStartLights* m_lights; // 0x60
	void* m_unk0x64;        // 0x64 script started by FUN_00410810
};

#endif // STARTLIGHTS_H
