#ifndef FOYER_H
#define FOYER_H

#include "posobject.h"
#include "hud.h"
#include "objectfactory.h"

// Unit 0x43a0d0 - 0x43b370: the foyer (the hub the player walks around in between races): its
// start positions (cFoyerStartPos), the hot spots registered with it (cFoyerHotSpot, in
// foyerhotspot.h) and the foyer controller object that the pointer at 0x55447c points at. The
// controller's name is not known; it keeps its provisional name cFoyerManager. Names of members are
// guesses from behaviour. Callee classes below are minimal declarations of code in other units.

class cFoyerHotSpot;
class cEventList;

// Pieces of other units: the game state gpRaceData (gamemanager.h sRaceData), the saved game
// gTheGameManager.m_pStoryManager (gameprogress.h cStoryManager), the SecondaryFX manager gTheGameManager.m_pSecondaryEffectsManager (secondaryfxmanager.h;
// its +0x58 is secondaryfxmanager.h cEffectScreenFades) and the HUD manager gTheGameManager.m_pHUDManager (hud.h cHUDManager)
// are Game Manager members (gamemanager.h).

// The object at +0x64 of the controller is the racer (aisupervisor.h cLegoRacer).
class cLegoRacer;

// The script object played on the foyer's characters is cutscene.h's cEventList (foyer.cpp includes it).

// The object names of the foyer (0x55e568): gameprogress.h g_progressScriptNames.

class cFoyerStartPos;

// Vector cleared by its constructor.
struct sFoyerVec3Zero : public Vector {
	sFoyerVec3Zero()
	{
		m_x = 0;
		m_y = 0;
		m_z = 0;
	}
	void operator=(const Vector& p_other)
	{
		Vector::operator=(p_other);
	}
};

// PS2 cDirectionalObj (vtable symbol + multidef GetObjectSize / dtor in foyer.cpp): a position plus a rotation, base
// of cFoyerStartPos (PS2 also of cRaceStartPos; on PC cRaceStartPos derives from cPositionalObj directly: its ctor
// 0x40ecb0 stores two vptrs, not three). Its vtable 0x530e00 is foyer's copy; the size getter folds with
// cRaceStartPos's (0x40ed50, both 0x74). Was our invented cPosRotObject (op155).
// SIZE 0x74
// VTABLE: LEGORACERS2 0x530e00
class cDirectionalObj : public cPositionalObj {
public:
	// UNSURE-SIG: cDirectionalObj ctor absent from PS2 function list (inlined); head + the subclass description's position and rotation (op169).
	cDirectionalObj(sInitCObject* p_desc, const Vector& p_pos, const Quaternion& p_rot) : cPositionalObj(p_desc, p_pos), m_rot(p_rot) {}

	// FUNCTION: LEGORACERS2 0x40ed50 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); }

	Quaternion m_rot; // 0x64
};

// A cFoyerStartPos's description: the common head, position, rotation, then the start slot in the dword the placement
// reader calls CoF. UNSURE-NAME (no PS2 ctor or layout; op169).
struct sInitFoyerStartPos : public sInitCObject {
	Vector m_pos;     // 0x34
	Quaternion m_rot; // 0x40
	int m_slot;       // 0x50 eFoyerHotSpotType index (cFoyerManager::RegisterStartPos)
};

// A place the player can start in the foyer; registers itself with the controller by slot.
// SIZE 0x78
// VTABLE: LEGORACERS2 0x530dac
class cFoyerStartPos : public cDirectionalObj {
public:
	cFoyerStartPos(sInitFoyerStartPos* p_desc) : cDirectionalObj(p_desc, p_desc->m_pos, p_desc->m_rot), m_slot(p_desc->m_slot) {}

	int GetObjectSize();
	void InitialiseObject();
	void ShutDownObject();

	int m_slot; // 0x74 (stored after the cDirectionalObj vptr, 0x43a279)
};

// VTABLE: LEGORACERS2 0x530d9c
class cRegisterFoyerStartPos : public cObjectFactory {
public:
	cRegisterFoyerStartPos(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43a200
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitFoyerStartPos*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cFoyerStartPos((sInitFoyerStartPos*) p_desc);
	}
};

// PS2 sInitFoyerManager (cFoyerManager::cFoyerManager(sInitFoyerManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper). UNSURE-NAME (no PS2 cFoyerManager ctor in the map; named like its siblings)
struct sInitFoyerManager : public sInitCObject {
	sInitFoyerManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// PS2 names the type (cFoyerManager::DoScreenFade(eFoyerStateType)); UNSURE-NAME: the enumerators are ours, from
// what UpdateObject does in each state.
enum eFoyerStateType {
	tFoyerStateStart = 0,
	tFoyerStateIdle = 1,
	tFoyerStateScript = 2,
	tFoyerStateFade = 3,
	tFoyerStateStartRace = 4,
	tFoyerStateTeleport = 5,
	tFoyerStateStartBonus = 6,
	tFoyerStatePrompt = 7,
	tFoyerStateQuit = 8,
	tFoyerStateNone = 9
};

// UNSURE-NAME (PS2 names the type only: SetFoyerTargetHotSpot(eFoyerHotSpotType)). One index space for the hot spots
// and the start positions: races (track = spot - Race + 1; the fifth is the boss), bonus games, then one jump point
// per world. Each name is the first of its group.
enum eFoyerHotSpotType {
	tFoyerHotSpotRace = 0,
	tFoyerHotSpotBossRace = 4,
	tFoyerHotSpotBonus = 5,
	tFoyerHotSpotJumpPoint = 8
};

// UNSURE-NAME: the values of cFoyerManager::m_script above eStoryScript (gameprogress.h). JumpShort .. DefeatBosses
// follow g_unk0x541c0c; the last two name the event lists UpdateObject loads for them.
enum eFoyerScript {
	tFoyerScriptJumpShort = 7,
	tFoyerScriptJumpFull = 8,
	tFoyerScriptGoAway = 9,
	tFoyerScriptNoJump = 10,
	tFoyerScriptDefeatBosses = 11,
	tFoyerScriptIntro = 12,
	tFoyerScriptWorldCompleted = 13
};

// The foyer controller: the Game Manager's "Foyer Manager" (m_unk0x84, ctor 0x43a2f0; a state machine over eFoyerStateType).
// SIZE 0x15c
// VTABLE: LEGORACERS2 0x530e54
class cFoyerManager : public cObject {
public:
	cFoyerManager(sInitFoyerManager* p_desc);
	virtual ~cFoyerManager();

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14
	int UpdateObject(float p_time); // VTable0x18: 0x43a480: the state machine
	// FUNCTION: LEGORACERS2 0x4954a0 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // 0x4954a0 (shared)

	void RegisterHotSpot(const cFoyerHotSpot* p_spot); // m_hotSpots[p_spot->m_index] = p_spot
	void UnregisterHotSpot(const cFoyerHotSpot* p_spot); // m_hotSpots[p_spot->m_index] = 0
	void RegisterStartPos(const cFoyerStartPos* p_pos); // m_startPos[p_pos->m_slot] = p_pos (slot in range)
	void UnregisterStartPos(const cFoyerStartPos* p_pos); // clear it


	void Begin();
	void EndFoyer();
	void QuitFoyer();
	void GoToWorld(int p_a);
	void GoToRace(int p_a);
	void GoToBonus(int p_a, int p_b);
	void DoScreenFade(eFoyerStateType p_nextState);
	void FreezePlayers(int p_a);
	int GetTargetPos(Vector& p_out);
	void SetTargetPos(int p_a);
	void SetFoyerTargetTrigger(int p_i);
	void SetFoyerTargetHotSpot(eFoyerHotSpotType p_i);
	void LoadJumpPointScripts(int p_a);
	void DestroyJumpPointScripts(int p_a);
	void GetJumpPointScriptFileName(sFileName& p_out, int p_a, int p_b, int p_c);
	void NotifyScriptHasStarted(int p_i);
	void ActivateJumpPointScript(int p_i);
	void SetBossGate();
	void SetChallengePositions(int p_a);

	eFoyerStateType m_state;                 // 0x58
	eFoyerStateType m_nextState;             // 0x5c
	int m_hotSpot;               // 0x60 eFoyerHotSpotType under the player (UNSURE-NAME)
	cLegoRacer* m_unk0x64;      // 0x64
	cFoyerHotSpot* m_hotSpots[13]; // 0x68
	cFoyerStartPos* m_startPos[13]; // 0x9c
	sFoyerVec3Zero m_pos;        // 0xd0
	int m_hasPos;                // 0xdc
	int m_unk0xe0;               // 0xe0
	int m_unk0xe4;               // 0xe4
	int m_unk0xe8;               // 0xe8
	cEventList* m_jumps[5][5];    // 0xec [level][GetStartOfFoyerScript result - 7] (0x43a480 / 0x43b000 index it from 0xd0 + 4 * (5 * level + result))
	cEventList* m_scriptList;     // 0x150 the running script (UNSURE-NAME)
	int m_script;                // 0x154 its id: eStoryScript / eFoyerScript (UNSURE-NAME)
	float m_unk0x158;            // 0x158
	void FollowTheArrow(); // PS2 (no PC body; return type assumed)
};

// gTheGameManager.m_pFoyerManager (the Game Manager's m_unk0x84): gamemanager.h.

#endif // FOYER_H
