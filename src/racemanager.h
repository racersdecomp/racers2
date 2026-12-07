#ifndef RACEMANAGER_H
#define RACEMANAGER_H

#include "gmglobals.h"
#include "objectlist.h"
#include "name.h"

// Unit 0x40b8c0 - 0x40eb60: the "Race Manager" (the Game Manager's member at +0x7c, g_unk0x554474;
// constructor 0x40b9c0, vtable 0x52f740, 0x7c bytes). It is the game mode object of the race
// itself: it owns the checkpoint supervisor (0x64), the AI supervisor (0x68) and the start lights
// (0x6c), and its per frame update (0x40bb20) walks the race through its states:
//   0 setup, 1 wait for the start lights, 2 racing, 3 (winner cutscene wait, 60 s limit),
//   4 finish delay, 5 network wait, 6 finish (choose a cutscene), 7 cutscene, 8 leave,
//   9 fade out then leave, 10 shut down, 12 restart.
// PS2 cRaceManager (was sUnk0x554474). The earlier names cGmObj0x7c (gamemgr.h), cGfG554474 (gameflow.h)
// and cNetScreenB (gamenet.h) are all this class.

class cStartOfRace;
class cCheckPointSupervisor;
class cAIManager;
class cEventList;
struct sObjectDescHeader;

// The record at cRaceManager + 0x70: the local player's car (the first with kind 1).
// SIZE 0x70
struct sUnk0x554474Sub0x70 {
	char m_unk0x00[0x6c];
	int m_unk0x6c; // 0x6c
};

// The lap record of a car (the pointer at +0x40 of the state record that aisupervisor.h calls
// sAIState). Only the used members are named.
struct sRaceLapRecord {
	char m_unk0x00[0x5c];
	float m_unk0x5c;   // 0x5c
	float m_unk0x60;   // 0x60
	char m_unk0x64[0x6c - 0x64];
	float m_unk0x6c;   // 0x6c best race time
	char m_unk0x70[0x78 - 0x70];
	int m_unk0x78;     // 0x78 number of lap times
	float* m_unk0x7c;  // 0x7c the lap times
};

// The race state of a car (cLegoRacer::m_unk0x120, sAIState in aisupervisor.h) as this unit reads it.
struct sRaceCarState {
	char m_unk0x00[0x2c];
	int m_lap;                    // 0x2c
	int m_laps;                   // 0x30
	float m_unk0x34;              // 0x34 progress through the lap
	unsigned int m_flags;         // 0x38
	char m_unk0x3c[4];
	sRaceLapRecord* m_unk0x40;    // 0x40
};

// SIZE 0x7c
// VTABLE: LEGORACERS2 0x52f740
struct cRaceManager : public cObject {
	int CheckHumanRacersForButtonPress(int p_button); // PS2 name (no PC body; return type not attested)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cRaceManager(sObjectDescHeader* p_desc); // 0x40b9c0
	~cRaceManager();                         // 0x40ba30 (deleting destructor 0x40ba10)

	void InitialiseObject();           // 0x40ba40: create the start lights manager
	int UpdateObject(float p_time);  // VTable0x18: 0x40bb20: the race state machine
	void ShutDownObject();           // 0x40baf0: destroy the start lights manager
	// FUNCTION: LEGORACERS2 0x40ba00
	virtual int GetObjectSize() { return sizeof(*this); }

	void AdjustDynamicDifficulty();           // adjust the saved rubber banding value by how the human did
	void AdjustDynamicCatchup();           // rubber banding of the cars
	void EndRace(int p_flag); // shut the race down
	void RestartRace(int p_a);    // restart
	void NextRace(int p_a, int p_b, int p_c); // start a given cup / track
	void QuitRace(int p_a);    // leave the race
	void QuitRaceToBonus(int p_a);    // go to track p_a + 1 of the cup
	cEventList* GetEndOfRaceScript(int p_won); // the cutscene to play after the race
	int PriorToUpdatingCarUpgradeStatusDecideWhetherOrNotToPlayEndOfRaceScripts();
	void StopRacersAndWeapons();
	void SetCinematicsEnabled(int p_a);
	void LoadSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr();
	void RemoveSoundsThatNeedLoadingLastCosOfThePoxyPCSoundEngineGrrrrrrr();

	int m_state;                             // 0x58
	float m_time;                            // 0x5c
	int m_unk0x60;                           // 0x60 non-zero: replay / second pass (no human control)
	cCheckPointSupervisor* m_unk0x64;        // 0x64 the "CP Supervisor"
	cAIManager* m_unk0x68;                   // 0x68 the "AI Supervisor"
	cStartOfRace* m_unk0x6c;          // 0x6c "Start of Race Manager"
	sUnk0x554474Sub0x70* m_unk0x70;          // 0x70
	cEventList* m_unk0x74;                    // 0x74
	int m_unk0x78;                           // 0x78
};

#endif // RACEMANAGER_H
