#ifndef GAMENET_H
#define GAMENET_H

#include "gmglobals.h"
#include "chatbox.h"
#include "factoryrefs.h"
#include "objectlist.h"
#include "overlay.h"
#include "random.h"
#include "startlights.h"
#include "terrain.h"
#include "unk554470.h"
#include "unk5544a8.h"

// Game-side network session / lobby object (unit 0x493450 - 0x494ea0). The object is created
// elsewhere (its constructor has no caller in the code) and the global at 0x5544b0 points at it.
// It talks to the engine's network layer through gpNetworkManager (cControllerSync in controller.h,
// slots 0x04 - 0x68 typed there). The name cNetworkControl is a guess from the strings ("TEST SERVER",
// "xxx's Game", "TESTNAME", "Server thinks there are %d laps").

// Player name, wide characters (filled with '-' by the constructor at 0x40aef0).
// SIZE 0x14
struct sNetName {
	inline sNetName(); // = gamemanager.h sPlayerName::FUN_0040aef0 (inline in gamenet.cpp)

	wchar_t m_name[10]; // 0x00
};

// 4 dwords, cleared by the constructor.
// SIZE 0x10
struct sNetVec4 {
	sNetVec4() : m_a(0), m_b(0), m_c(0), m_d(0) {}

	int m_a; // 0x00
	int m_b; // 0x04
	int m_c; // 0x08
	int m_d; // 0x0c
};

// 0x14 bytes with an empty out-of-line constructor (shared with sVec2, 0x409190).
// SIZE 0x14
struct sNetRec {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sNetRec() {} // 0x409190, folded with every empty constructor

	int m_data[5]; // 0x00
};

// The settings copied between a settings record and a player slot (0xbd dwords).
// SIZE 0x2f4
struct sNetBlob {
	int m_data[0xbd]; // 0x00
};

// One player slot. m_id is the network id, -1 for an empty slot.
// SIZE 0x334
struct sNetPlayer {
	sNetPlayer() {}

	int m_id;                // 0x00
	sNetName m_name;         // 0x04
	int m_unk0x18;           // 0x18
	int m_unk0x1c;           // 0x1c
	unsigned int m_flags;    // 0x20 bits 0, 1, 2: ready flags
	float m_unk0x24;         // 0x24
	int m_unk0x28;           // 0x28
	unsigned int m_unk0x2c;  // 0x2c deadline (frame)
	sNetVec4 m_unk0x30;      // 0x30
	int m_unk0x40[9];        // 0x40 first part of the blob
	sNetRec m_recs[36];      // 0x64
};

// A racer, as far as the session uses it.
class cNetRacer {
public:
	void SetRacerControl(int p_a); // cLegoRacer's (aisupervisor.h; inline in gamenet.cpp)

	char m_unk0x00[0x5c];
	int m_playerId; // 0x5c
	int m_unk0x60;  // 0x60
	int m_unk0x64;  // 0x64
	int m_unk0x68;  // 0x68
};

// The settings record the pointer at 0x53e3c0 points at, as far as this unit uses it.
struct sNetSettings {
	char m_unk0x00[8];
	int m_unk0x08;                // 0x08
	int m_unk0x0c;                // 0x0c
	int m_unk0x10;                // 0x10
	char m_unk0x14[4];
	int m_numRacers;              // 0x18
	char m_unk0x1c[0xc];
	cNetRacer* m_racers[1];       // 0x28
	char m_unk0x2c[0x40];
	sNetBlob m_blob;              // 0x6c
	char m_unk0x360[0x10];
	sNetVec4 m_unk0x370;          // 0x370
	char m_unk0x380[0x16ec];
	int m_unk0x1a6c;              // 0x1a6c
	char m_unk0x1a70[8];
	int m_unk0x1a78[10];          // 0x1a78
	int m_unk0x1aa0[10];          // 0x1aa0
	int m_unk0x1ac8[10];          // 0x1ac8
};

// The player profile record at 0x53e3bc: a wide-character name at +4 and a table of lap counts.
struct sNetProfile {
	int m_unk0x00;      // 0x00
	sNetName m_name;    // 0x04
};

// Network messages built by the session.
struct sNetMessage19 {
	int m_type;  // 0x00 0x19
	int m_id;    // 0x04
	int m_frame; // 0x08
};

struct sNetMessage29 {
	int m_type;  // 0x00
	int m_value; // 0x04
};

struct sNetMessage4 {
	sNetMessage4() : m_type(4) {}
	int m_type;      // 0x00 4
	sNetName m_name; // 0x04
	int m_flag;      // 0x18
};

struct sNetMessage3 {
	sNetMessage3() : m_type(3) {}

	int m_type;      // 0x00 3
	sNetVec4 m_vec;  // 0x04
	int m_flag;      // 0x14
};

struct sNetMessage2 {
	int m_type;      // 0x00 2
	sNetBlob m_blob; // 0x04
	int m_flag;      // 0x2f8
};

// Sent by ServerStartingRace (0xbc bytes).
struct sNetMessage16 {
	int m_type;        // 0x00 0x16
	int m_unk0x04;     // 0x04
	int m_unk0x08;     // 0x08
	int m_unk0x0c;     // 0x0c
	int m_laps;        // 0x10
	int m_count;       // 0x14
	int m_ids[8];      // 0x18
	int m_numRecs;     // 0x38
	int m_recsA[10];   // 0x3c
	int m_recsB[10];   // 0x64
	int m_recsC[10];   // 0x8c
	int m_frames;      // 0xb4
	int m_timer;       // 0xb8
};

// The sound / event object at +0x8c of the global at 0x554470.
class cNetSound {
public:
	void End();
	void FUN_00423a30(int p_id, sVec2* p_pos, float p_volume);
};

// The global at 0x554470 is cUnk0x554470 (unk554470.h; m_unk0x8c is the cNetSound).

// Screen / menu objects the session pokes (globals at 0x554478 is battlemanager.h cBattleManager,
// 0x554474, 0x5544a8).

// 0x53e3c0 (sGameState, terrain.h) and 0x53e3bc (sGameSettings, gamemanager.h) as this unit sees them.
struct sGameSettings; // gamesettings.h
extern sGameSettings* gpGameData;
inline sNetSettings* FUN_inline_NetSettings() { return (sNetSettings*) gpRaceData; }
inline sNetProfile* FUN_inline_NetProfile() { return (sNetProfile*) gpGameData; }

// VTABLE: LEGORACERS2 0x5342bc
// SIZE 0x2b0c
class cNetworkControl : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cNetworkControl(sObjectDesc* p_desc);
	// 0x493690 is the scalar deleting destructor with this inline body expanded; not annotated
	~cNetworkControl() { ((cGameManager*) &m_chat.m_keys)->FUN_00479030(); }

	int UpdateObject(float p_time);                  // VTable0x18: 0x493a40
	void StopServer(); // PS2 name (no PC body; return type not attested)
	void StopClient(); // PS2 name (no PC body; return type not attested)
	// GetObjectSize on the PS2 (multidef there: an in-class definition); a virtual slot 20.
	// FUNCTION: LEGORACERS2 0x493680
	virtual int GetObjectSize() { return sizeof(*this); }

	void FUN_004936d0();
	void DeadPlayerCallback(int p_id, int p_frames);
	int StartServer();
	void StartTheRace();
	int StartClient();
	void SendPingResponse();
	void NeitherServerNorClient();
	void UpdateServerList();
	int ConnectToServer(int p_index);
	void ProcessServer(float p_time);
	void ReceiveRaceInformation(int p_to);
	void SendRaceInfo(int p_to);
	void RequestName(int p_to);
	void BroadcastMyName(int p_to);
	void BroadcastMyCar(int p_to);
	void BroadcastMyMinifig(int p_to);
	void ServerStartingPreRace();
	void ServerStartingRace();
	void ProcessClient(float p_time);
	void MaintainPlayerData(float p_time);
	int CheckDataIsPresent(float p_time);
	void LoadingComplete();
	void BroadcastSyncPulse();
	void GetMyDataFromGameManager();
	sNetName* GetPlayerName(int p_index);
	void NetworkRacerFinished(int p_id);
	int CanEndRace();
	void ThatsItManGameOverManGameOver();
	void LetsGoNextRaceDriverTypePeople();
	void IQuiteEnjoyedThatSoLetsDoItAgain();

	int FUN_inline_FindPlayer(int p_id)
	{
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_id == p_id) {
				return i;
			}
		}

		return -1;
	}

	int m_state;                  // 0x58
	int m_mode;                   // 0x5c 1 = server, 2 = client, 3 = none
	int m_serverState;            // 0x60
	int m_clientState;            // 0x64
	float m_timer;                // 0x68
	char m_unk0x6c[0x830];        // 0x6c
	char m_sessions[0x2bc];       // 0x89c session list
	int m_maxSessions;            // 0xb58
	String24 m_gameName;           // 0xb5c
	cChatHandler m_chat;              // 0xb74
	float m_countdown;            // 0xe4c
	sNetPlayer m_players[8];      // 0xe50
	int m_unk0x27f0;              // 0x27f0
	int m_unk0x27f4;              // 0x27f4
	int m_unk0x27f8;              // 0x27f8
	int m_laps;                   // 0x27fc
	int m_numPlayers;             // 0x2800
	cPacketTracker m_pool;             // 0x2804
	int m_unk0x2a84;              // 0x2a84
	int m_unk0x2a88;              // 0x2a88
	int m_numRecs;                // 0x2a8c
	int m_unk0x2a90[10];          // 0x2a90
	int m_unk0x2ab8[10];          // 0x2ab8
	int m_unk0x2ae0[10];          // 0x2ae0
	int m_unk0x2b08;              // 0x2b08
};

// The global at 0x5544b0 (declared as chatbox.h's view sUnk0x5544b0) is this session.
inline cNetworkControl* FUN_inline_Session() { return (cNetworkControl*) g_unk0x5544b0; }

#endif // GAMENET_H
