#ifndef STARTLIGHTS_H
#define STARTLIGHTS_H

#include "particle.h"
#include "posobject.h"
#include "objectfactory.h"

struct sUnk0x4c06d0;
class cPointLight;
class cSoundVoice;

// The race-start (start line power) constants. This is the original's Race Start header (PS2 Race Start.cpp pairs
// startlights.cpp): StartLightRenderGroupIndex is a header static whose per-file copies sit in exactly the 38 PS2
// files that are the 38 units with the RS_* start-up initialisers on PC (hsolve4 fingerprint, hsolve5 include graph:
// notes/research/include_graph.md). Every including unit gets its own copies: the two plain consts in .rdata and,
// for the two derived values, a start-up initialiser each (in this order) and a .bss copy.
// - Readers: cStartLightsManager::CalcCurrPossStartLinePower reads the derived pair (x * k - bias, then * rate);
//   cCarAIObject::StartSequenceInitiated and the Berg / Mech AI overrides read the plain pair.
// - The PS2 build folded the four RS_* values (no symbols), so their names are UNVERIFIED. The derived values' names
//   put them where the original units have them in .bss (rule D10): RS_PowerRate before MF_IntoRunBlend,
//   RS_PowerBias between MF_IntoRunBlend and MF_BuilderAnimBlend (gamestatics.h).
const float RS_PowerWindowTime = 0.8f;
const float RS_PowerBias = RS_PowerWindowTime * 3.0f - RS_PowerWindowTime;
const float RS_PowerStepTime = 0.25f;
const float RS_PowerRate = 1.0f / RS_PowerStepTime;
// PS2 name: an unreferenced local data symbol in exactly the 38 original files that include this header (LR2.MAP).
// Never read on either platform; type and initial value are not attested, position in the header UNSURE.
static int StartLightRenderGroupIndex;

// Race start position (a position and a rotation). The description's rotation is copied inline.
// SIZE 0x74
// VTABLE: LEGORACERS2 0x52f7f4
class cRaceStartPos : public cPositionalObj {
public:
	cRaceStartPos(sObjectDesc* p_desc) : cPositionalObj(p_desc), m_rot(p_desc->m_placement.m_rot) {}

	// FUNCTION: LEGORACERS2 0x40ed50
	virtual int GetObjectSize() { return sizeof(*this); }

	Quaternion m_rot; // 0x64
};

// VTABLE: LEGORACERS2 0x52f7e4
class cRegisterRaceStartPos : public cObjectFactory {
public:
	cRegisterRaceStartPos(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x40ecb0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.FUN_inline_SetFlag(4);

		return new cRaceStartPos((sObjectDesc*) p_desc);
	}
};

class cStartLightsManager;

// A sound voice (soundmanager.h).
typedef cSoundVoice cStartLightsVoice;

// The car the lights are for: a cObject whose +0x54 part is the body and whose +0x168 is its position.
class cStartLightsCar : public cObject {
public:
	char m_unk0x58[0x168 - 0x58]; // 0x58
	Vector m_unk0x168;             // 0x168
};

// The race manager's cars (0x554474 +0x64): the one the camera follows is m_cars[m_index].
struct sStartLightsCars {
	char m_unk0x00[0x68];        // 0x00
	cStartLightsCar* m_cars[51]; // 0x68
	int m_index;                 // 0x134
};

// The six particle nodes that make up the lights of a cStartLightsManager; embedded at 0x5c in it and
// built inline by its constructor. The name is a guess.
// SIZE 0x30
// VTABLE: LEGORACERS2 0x52f900
class cStartLights : public cEffectRenderer {
public:
	cStartLights(cStartLightsManager* p_owner) : m_count(0), m_unk0x20(0), m_flag(0), m_owner(p_owner)
	{
		for (int i = 0; i < 6; i++) {
			m_nodes[i] = 0;
		}
	}

	virtual void Initialise(); // 0x00: take the six nodes from the pool
	virtual int Update();  // 0x04: set the colour from m_unk0x28 and the owner's state
	virtual void Render(); // 0x08: draw the first node if it is in view
	virtual void RenderDirectly(void* p_unused); // 0x0c: draw the nodes
	virtual void Shutdown(); // 0x10: give the nodes back

	void SetupLights();         // not virtual: place the six lights around the car

	cParticle* m_nodes[6]; // 0x04
	int m_count;                  // 0x1c
	int m_unk0x20;                // 0x20
	int m_flag;                   // 0x24
	float m_unk0x28;              // 0x28
	cStartLightsManager* m_owner;        // 0x2c
};

// The light source the start lights create (0xb0 bytes, vtable 0x52f914) is a cPointLight (light.h).
typedef cPointLight cStartLightSource;

// The countdown lights of the race start.
// SIZE 0xb8
// VTABLE: LEGORACERS2 0x52f8ac
class cStartLightsManager : public cObject {
public:
	cStartLightsManager(sObjectDesc* p_desc);
	~cStartLightsManager();

	void InitialiseObject();        // 0x40f3d0
	int UpdateObject(float p_time); // VTable0x18: 0x40fdd0
	void ShutDownObject();        // 0x40f790
	void Render();        // vtable+0x30 (0x410330)
	// FUNCTION: LEGORACERS2 0x40f390
	virtual int GetObjectSize() { return sizeof(*this); }

	void FUN_00410040();
	void FUN_00410090(int p_which, int p_unused);
	float CalcCurrPossStartLinePower();
	void RemoveStartSounds();
	void Begin(int p_a);
	void LoadStartSounds();          // creates the two sounds ("321" and "Go")

	cStartLightsCar* m_unk0x58;     // 0x58 the car
	cStartLights m_lights;        // 0x5c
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

// sInitCObject: objectlist.h.

// The global at 0x53e3c0 (game / mode settings): gamemanager.h's sRaceData.

// The Race Manager at 0x554474 (cRaceManager) is racemanager.h.

int FUN_004b4a60(const char* p_switch);
int GetForceFeedbackDevice(const char* p_switch, char* p_value, int p_size);
class cEventList;
// The global at 0x554484 is the saved game cStoryManager (gameprogress.h; awarddisplay.cpp reads its
// unlock sets at +0x1df4 / +0x1dfc).

// The description cStartOfRace is created from: the object description head and nothing
// more, but a type of its own that is built from a head (the PS2 build names it sInitStartOfRace
// and the constructor takes a pointer to one). Being a separate object copied from the head
// temporary is what gives 0x40ba40 its second 0x34-byte stack slot. (Moved here from
// racemanager.cpp by hdrsys2: its own class's header.)
struct sStartLightsManagerDesc : public sInitCObject {
	sStartLightsManagerDesc(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// UNSURE-NAME: states of cStartOfRace::m_state, named after what the code does in each.
enum eStartOfRaceState {
	tStartOfRaceStateBegin = 0,
	tStartOfRaceStateFlyover = 1,
	tStartOfRaceStateScript = 2,
	tStartOfRaceStateDelay = 3,
	tStartOfRaceStateCountdown = 4,
	tStartOfRaceStateGo = 5,
	tStartOfRaceStateDone = 6
};

// Runs the countdown of the race start ("Start Lights Manager"); owns the cStartLightsManager.
// SIZE 0x68
// VTABLE: LEGORACERS2 0x52f964
class cStartOfRace : public cObject {
public:
	cStartOfRace(sObjectDesc* p_desc);
	~cStartOfRace();

	void InitialiseObject();           // 0x4103c0
	int UpdateObject(float p_time);  // VTable0x18: 0x4104a0
	int GetStartOfRaceScript();            // starts the "/script" cutscene (ignores this)
	void ShutDownObject();           // 0x410470
	// FUNCTION: LEGORACERS2 0x410380
	virtual int GetObjectSize() { return sizeof(*this); }

	void End();
	void RestartTimersAndObjects();           // shows the race timer (ignores this)

	eStartOfRaceState m_state;           // 0x58
	float m_time;          // 0x5c
	cStartLightsManager* m_lights; // 0x60
	void* m_unk0x64;        // 0x64 script started by GetStartOfRaceScript
};

#endif // STARTLIGHTS_H
