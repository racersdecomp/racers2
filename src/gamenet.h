#ifndef GAMENET_H
#define GAMENET_H

#include "gamemanager.h"
#include "network.h"
#include "chatbox.h"
#include "objectlist.h"
#include "terrain.h"
#include "unk5544a8.h"

// Game-side network session / lobby object (unit 0x493450 - 0x494ea0). The object is created
// elsewhere (its constructor has no caller in the code) and the global at 0x5544b0 points at it.
// It talks to the engine's network layer through gpNetworkManager (cNetworkManager, network.h). The name
// cNetworkControl is PS2's (Network Control.cpp); it was first guessed from the strings ("TEST SERVER",
// "xxx's Game", "TESTNAME", "Server thinks there are %d laps").

// One player slot. m_id is the network id, -1 for an empty slot.
// SIZE 0x334
struct sNetPlayer {
	sNetPlayer() {}

	int m_id;                // 0x00
	sPlayerName m_name;         // 0x04
	float m_missingTime;     // 0x18 UNSURE-NAME: seconds absent from the sync's player list
	int m_hasReported;       // 0x1c UNSURE-NAME: counted against m_numPlayers before the next step
	unsigned int m_flags;    // 0x20 bits 0, 1, 2: ready flags
	float m_responseTime;    // 0x24 UNSURE-NAME: seconds since the pre-race message; sets the start delay
	int m_isAwaitingResponse; // 0x28 UNSURE-NAME
	unsigned int m_dropFrame; // 0x2c UNSURE-NAME: frame at which a dead player's car goes to the computer
	sCharacterInfo m_character;     // 0x30
	sBrickCreationWrapper m_bricks; // 0x40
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
	sPlayerName m_name; // 0x04
	int m_flag;      // 0x18
};

struct sNetMessage3 {
	sNetMessage3() : m_type(3) {}

	int m_type;      // 0x00 3
	sCharacterInfo m_vec;  // 0x04
	int m_flag;      // 0x14
};

struct sNetMessage2 {
	int m_type;      // 0x00 2
	sBrickCreationWrapper m_blob; // 0x04
	int m_flag;      // 0x2f8
};

// Sent by ServerStartingRace (0xbc bytes).
struct sNetMessage16 {
	int m_type;        // 0x00 0x16
	eRaceType m_raceType; // 0x04
	int m_worldID;     // 0x08
	int m_trackID;     // 0x0c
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
// The global at 0x554470 is cSecondaryManager (unk554470.h; m_unk0x8c is its cMessageBox).

// Screen / menu objects the session pokes (globals at 0x554478 is battlemanager.h cBattleManager,
// 0x554474, 0x5544a8).

// 0x53e3c0 (sRaceData, gamemanager.h) and 0x53e3bc (sGameData, gamemanager.h) as this unit sees them.
struct sGameData; // gamesettings.h

struct sPacket_CarData;     // PS2 packet types (hdr28)
struct sPacket_MinifigData;
struct sPacket_NameData;

// PS2 sInitNetworkControl (cNetworkControl::cNetworkControl(sInitNetworkControl*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitNetworkControl : public sInitCObject {
	sInitNetworkControl(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// UNSURE-NAME: values of cNetworkControl::m_mode / m_serverState / m_clientState (the members stay int; no PS2 enum),
// named from what gamenet.cpp does in each. Values not listed (server 5, 7, 9; client 7, 9) have no evidenced role.
enum eNetControlMode { eNetControlModeServer = 1, eNetControlModeClient = 2, eNetControlModeNone = 3 };
enum eNetServerState {
	eNetServerStateIdle = 0,
	eNetServerStateCreating = 1,       // server up, waiting for the local player id
	eNetServerStateLobby = 2,
	eNetServerStateLoading = 3,        // waiting for every player's data
	eNetServerStateStartCountdown = 4, // then ServerStartingRace
	eNetServerStateSyncCountdown = 6,  // then BroadcastSyncPulse
	eNetServerStateRaceFinished = 8,
	eNetServerStateNone = 0xb
};
enum eNetClientState {
	eNetClientStateIdle = 0,
	eNetClientStateEnumerating = 1,
	eNetClientStateConnecting = 2,
	eNetClientStateJoining = 3,        // connected, waiting for the local player id
	eNetClientStateLobby = 4,
	eNetClientStateLoading = 5,        // waiting for every player's data
	eNetClientStateWaitStart = 6,
	eNetClientStateWaitSync = 8,
	eNetClientStateRaceFinished = 10,
	eNetClientStateFinishSent = 0xb,
	eNetClientStateNone = 0xd
};

// VTABLE: LEGORACERS2 0x5342bc
// SIZE 0x2b0c
class cNetworkControl : public cObject {
public:
	void InitialiseObject() { cObject::InitialiseObject(); } // slot 4, 0x43a3c0 (shared jmp thunk; PS2 body)
	virtual void ShutDownObject(); // out of line (PS2)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cNetworkControl(sInitNetworkControl* p_desc);
	// 0x493690 is the scalar deleting destructor with this inline body expanded; not annotated
	~cNetworkControl() {}

	int UpdateObject(float p_time);                  // VTable0x18: 0x493a40
	void StopServer(); // PS2 name (no PC body; return type not attested)
	void StopClient(); // PS2 name (no PC body; return type not attested)
	// GetObjectSize on the PS2 (multidef there: an in-class definition); a virtual slot 20.
	// FUNCTION: LEGORACERS2 0x493680
	virtual int GetObjectSize() { return sizeof(*this); }

	void ClearNetPlayerData();
	void DeadPlayerCallback(int p_id, unsigned int p_frames);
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
	sPlayerName* GetPlayerName(int p_index);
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

	// Inline in the chat box and the network results (no out-of-line copy; 0x494cd0 GetPlayerName also tests the
	// ready flag and the player count).
	sPlayerName* FUN_inline_GetPlayerName(int p_index)
	{
		if (p_index == -1) {
			return 0;
		}

		return &m_players[p_index].m_name;
	}

	int m_state;                  // 0x58
	int m_mode;                   // 0x5c eNetControlMode
	int m_serverState;            // 0x60 eNetServerState
	int m_clientState;            // 0x64 eNetClientState
	float m_timer;                // 0x68
	char m_unk0x6c[0x830];        // 0x6c
	sNetSessionInfo m_sessions[5]; // 0x89c session list (PS2 GetSessions takes cNetworkSessionDescription*)
	int m_maxSessions;            // 0xb58
	String24 m_gameName;           // 0xb5c
	cChatHandler m_chat;              // 0xb74
	float m_countdown;            // 0xe4c
	sNetPlayer m_players[8];      // 0xe50
	eRaceType m_raceType;         // 0x27f0 UNSURE-NAME
	int m_worldID;                // 0x27f4 UNSURE-NAME
	int m_trackID;                // 0x27f8 UNSURE-NAME
	int m_laps;                   // 0x27fc
	int m_numPlayers;             // 0x2800
	cPacketTracker m_pool;             // 0x2804
	int m_isChatEntryOpen; // 0x2a84 UNSURE-NAME
	int m_isHostLost; // 0x2a88 UNSURE-NAME
	int m_numRecs;                // 0x2a8c
	int m_leagueWorldIDs[10]; // 0x2a90 UNSURE-NAME
	int m_leagueTrackIDs[10]; // 0x2ab8 UNSURE-NAME
	int m_leagueNumLaps[10]; // 0x2ae0 UNSURE-NAME
	int m_randomSeed; // 0x2b08 UNSURE-NAME
	static void MessageHandler(void* p_data, int p_type, int p_from); // PS2, unreferenced (no PC code) (hdr28)
	void ReceiveCarData(int p_from, sPacket_CarData* p_packet); // PS2, unreferenced (no PC code) (hdr28)
	void ReceiveMinifigData(int p_from, sPacket_MinifigData* p_packet); // PS2, unreferenced (no PC code) (hdr28)
	void ReceiveName(int p_from, sPacket_NameData* p_packet); // PS2, unreferenced (no PC code) (hdr28)
	void RequestCarData(int p_to); // PS2, unreferenced (no PC code) (hdr28)
	void RequestMinifigData(int p_to); // PS2, unreferenced (no PC code) (hdr28)
};

// The Game Manager member at 0x5544b0 (pNetControl) is this session.
inline cNetworkControl* FUN_inline_Session() { return gTheGameManager.m_pNetControl; }

#endif // GAMENET_H
