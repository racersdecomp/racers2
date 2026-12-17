#include "speedconv.h"
#include "startlights.h"
#include "gamestatics.h"
#include "gamenet.h"
#include "battlemanager.h"
#include "gamemanager.h"

#include "factoryrefs.h"
#include "maths.h"

#include <string.h>

#include "aisupervisor.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "textpair.h"
#include "racemanager.h"
#include "unk554470.h"
#include "timer.h"
#include "app.h"
#include "gameflow.h"
#include "debug.h"


// Unit 0x493450 - 0x494ea0. The 0x493450 jmp thunk and 0x493460 initialiser come from maths.h; the
// further dynamic initialisers are 0x493480 (RS_PowerBias), 0x4934b0 (RS_PowerRate), 0x4934e0
// (NoName, a name), 0x493500 (MF_IntoRunBlend) and 0x493530 (MF_BuilderAnimBlend).

// GLOBAL: LEGORACERS2 0x5342b8
static const float k_unk0x5342b8 = 2.0f;

// Hand-written fill macro (see display.cpp): immediate size, destination in a spilled local.
#define FILL_MEMORY(p_dst, p_value, p_size, p_label) \
	{ \
		void* fillDst = (p_dst); \
		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx \
		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 \
		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, fillDst __asm shr ecx, 2 \
		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx \
		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done: \
	}

// FloatToInt (hand-written fistp): maths.h.

// FUNCTION: LEGORACERS2 0x493550
int cLegoRacer2Application::WindowProcessor(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	if (p_msg >= 7 && p_msg > 8 && p_msg == 0x102 && FUN_inline_Session() != 0 &&
		(FUN_inline_Session()->m_serverState == eNetServerStateLobby || FUN_inline_Session()->m_clientState == eNetClientStateLobby) &&
		FUN_inline_Session()->m_isChatEntryOpen != 0) {
		FUN_inline_Session()->m_chat.m_keys.WriteChar(p_wParam);
		return 0;
	}

	return 1;
}

// GLOBAL: LEGORACERS2 0x578070
static float TotalTime;

// FUNCTION: LEGORACERS2 0x4935b0
cNetworkControl::cNetworkControl(sInitNetworkControl* p_desc)
	: cObject(tGeneral, p_desc, 0), m_state(0), m_mode(eNetControlModeNone), m_serverState(eNetServerStateNone), m_clientState(eNetClientStateNone),
	  m_gameName("TEST SERVER"), m_countdown(0), m_raceType((eRaceType) -1), m_worldID(-1), m_trackID(-1), m_isChatEntryOpen(0)
{
	m_state = 1;
}

// 0x493680 cNetworkControl::VTable0x50 is in-class (header).

// FUNCTION: LEGORACERS2 0x4936d0
void cNetworkControl::ClearNetPlayerData()
{
	for (int i = 0; i < 8; i++) {
		sNetPlayer* player = &m_players[i];
		FILL_MEMORY(player, 0, 0x334, fill);
		player->m_id = -1;
		player->m_hasReported = 0;
		player->m_dropFrame = -1;
	}
}

// FUNCTION: LEGORACERS2 0x493740
void DeadPlayerCallbackPassthrough(int p_id, unsigned int p_frames)
{
	if (FUN_inline_Session() != 0) {
		FUN_inline_Session()->DeadPlayerCallback(p_id, p_frames);
	}
}

// FUNCTION: LEGORACERS2 0x493760
void cNetworkControl::DeadPlayerCallback(int p_id, unsigned int p_frames)
{
	int index = FUN_inline_FindPlayer(p_id);
	m_players[index].m_dropFrame = gpControlInterface->m_frameOffset + p_frames;
	sNetMessage19 msg;
	msg.m_type = 0x19;
	msg.m_frame = gpControlInterface->m_frameOffset + p_frames;
	msg.m_id = p_id;
	gpNetworkManager->TransmitMessage(&msg, 0xc, 0x4b, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x4937f0
int cNetworkControl::StartServer()
{
	gpNetworkManager->ServerIsReady(0);
	m_gameName = String24("xxx's Game");
	m_gameName.m_name[0] = (char) gpGameData->m_playerName[0].m_chars[0];
	m_gameName.m_name[1] = (char) gpGameData->m_playerName[0].m_chars[1];
	m_gameName.m_name[2] = (char) gpGameData->m_playerName[0].m_chars[2];
	int result = gpNetworkManager->CreateSession(m_gameName.m_name);
	if (result != 0) {
		m_serverState = eNetServerStateCreating;
		gpNetworkManager->SetPlayerInfo("TESTNAME");
		m_chat.ClearLines();
		m_chat.ClearEditLine();
		gpNetworkManager->SetDeadPlayerCallback(DeadPlayerCallbackPassthrough);
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4938b0
void cNetworkControl::StartTheRace()
{
	gpNetworkManager->CloseServer();
	gpNetworkManager->SetDeadPlayerCallback(0);
	ClearNetPlayerData();
	m_serverState = eNetServerStateIdle;
	gpNetworkManager->ServerIsReady(0);
}

// FUNCTION: LEGORACERS2 0x4938f0
int cNetworkControl::StartClient()
{
	gpNetworkManager->EnumerateSessions();
	m_clientState = eNetClientStateEnumerating;
	m_countdown = 5.0f;
	UpdateServerList();
	gpNetworkManager->SetDeadPlayerCallback(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x493930
void cNetworkControl::SendPingResponse()
{
	if (m_clientState == eNetClientStateEnumerating) {
		gpNetworkManager->CancelSessionEnumeration();
	}

	gpNetworkManager->SetDeadPlayerCallback(0);
	gpNetworkManager->CloseClient();
	ClearNetPlayerData();
	m_clientState = eNetClientStateIdle;
}

// FUNCTION: LEGORACERS2 0x493970
void cNetworkControl::NeitherServerNorClient()
{
	m_mode = eNetControlModeNone;
	FUN_inline_SecondaryManager()->m_pMessageBox->End();
}

// FUNCTION: LEGORACERS2 0x493990
void cNetworkControl::UpdateServerList()
{
	m_maxSessions = 5;
	gpNetworkManager->GetSessions(m_sessions, &m_maxSessions);
}

// FUNCTION: LEGORACERS2 0x4939c0
int cNetworkControl::ConnectToServer(int p_index)
{
	if (p_index >= m_maxSessions) {
		return 0;
	}

	gpNetworkManager->CancelSessionEnumeration();
	gpNetworkManager->ConnectToSession(p_index);
	m_clientState = eNetClientStateConnecting;
	sPoint pos(0.5f, 0.5f);
	FUN_inline_SecondaryManager()->m_pMessageBox->Begin(0x10e, pos, 0.8f);
	m_timer = 10000.0f;
	return 1;
}

// FUNCTION: LEGORACERS2 0x493a40
int cNetworkControl::UpdateObject(float p_time)
{
	TotalTime += p_time;
	if (m_state == 7 && (m_mode == eNetControlModeServer || m_mode == eNetControlModeClient)) {
		gpNetworkManager->Update();
		m_pool.UpdateTrackers();
	}

	if (m_timer >= 0.0f) {
		m_timer -= p_time;
		if (m_timer <= 0.0f) {
			FUN_inline_SecondaryManager()->m_pMessageBox->End();
		}
	}

	if ((m_serverState >= 7 && m_serverState < 10) || (m_clientState >= 9 && m_clientState < 12)) {
		for (int i = 0; i < gpRaceData->m_numberOfRacers; i++) {
			int id = gpRaceData->m_pRacer[i]->m_networkID;
			int index = FUN_inline_FindPlayer(id);
			if (m_players[index].m_dropFrame != -1) {
				unsigned int offset = gpControlInterface->m_frameOffset;
				if (m_players[index].m_dropFrame <= gpControlInterface->GetRealTimeInputFrame() - offset) {
					gpRaceData->m_pRacer[i]->SetRacerControl(tRacerControlComputer);
					m_players[index].m_dropFrame = -1;
					FILL_MEMORY(&m_players[index], 0, 0x334, fill);
					m_players[index].m_id = -1;
					m_players[index].m_isAwaitingResponse = 0;
					m_players[index].m_dropFrame = -1;
				}
			}
		}
	}

	if (m_mode == eNetControlModeServer) {
		ProcessServer(p_time);
	}
	else if (m_mode == eNetControlModeClient) {
		ProcessClient(p_time);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x493c40
void cNetworkControl::ProcessServer(float p_time)
{
	if (m_serverState >= 0) {
		MaintainPlayerData(p_time);
	}

	for (int i = 0; i < 8; i++) {
		if (m_players[i].m_isAwaitingResponse != 0) {
			m_players[i].m_responseTime = p_time + m_players[i].m_responseTime;
		}
	}

	switch (m_serverState) {
	case eNetServerStateCreating: {
		int id = gpNetworkManager->GetLocalPlayerGameID();
		int index = FUN_inline_FindPlayer(id);
		if (index != -1) {
			GetMyDataFromGameManager();
			gpNetworkManager->ServerIsReady(1);
			m_serverState = eNetServerStateLobby;
			m_chat.m_playerId = gpNetworkManager->GetLocalPlayerGameID();
			return;
		}

		break;
	}
	case eNetServerStateLobby:
		m_chat.Update();
		return;
	case eNetServerStateLoading:
		if (CheckDataIsPresent(p_time) != 0) {
			LoadingComplete();
			m_serverState = eNetServerStateStartCountdown;
			m_countdown = 0;
			return;
		}

		break;
	case eNetServerStateStartCountdown:
	case eNetServerStateSyncCountdown: {
		int count = 0;
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_hasReported != 0) {
				count++;
			}
		}

		if (count == m_numPlayers) {
			m_countdown = m_countdown - p_time;
		}

		if (m_countdown < 0.0f) {
			if (m_serverState == eNetServerStateSyncCountdown) {
				BroadcastSyncPulse();
			}
			else {
				ServerStartingRace();
			}

			for (int i = 0; i < 8; i++) {
				m_players[i].m_hasReported = 0;
			}
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x493dd0
void cNetworkControl::ProcessClient(float p_time)
{
	sNetMessage29 msg;
	int state;
	if (m_clientState > 2) {
		MaintainPlayerData(p_time);
	}

	switch (m_clientState) {
	case eNetClientStateEnumerating:
		m_countdown = m_countdown - p_time;
		if (m_countdown < 0.0f) {
			gpNetworkManager->EnumerateSessions();
			m_countdown = 5.0f;
		}

		UpdateServerList();
		return;
	case eNetClientStateConnecting: {
		state = gpNetworkManager->GetConnectionStatus();
		if (state == tSessionHosting) {
			m_clientState = eNetClientStateJoining;
			m_countdown = 0.0f;
			m_chat.ClearLines();
			m_chat.ClearEditLine();
			return;
		}

		if (state == tSessionNone) {
			{
				sPoint pos(0.5f, 0.5f);
				FUN_inline_SecondaryManager()->m_pMessageBox->Begin(0x10d, pos, 0.8f);
				m_timer = 5.0f;
			}

			SendPingResponse();
			gTheGameManager.m_pMenuManager->PopMenu(1, 1);
			return;
		}

		break;
	}
	case eNetClientStateJoining:
		m_countdown = p_time + m_countdown;
		if (m_countdown > 3.0f) {
			int id = gpNetworkManager->GetLocalPlayerGameID();
			int index = FUN_inline_FindPlayer(id);
			if (index != -1) {
				m_countdown = 0.0f;
				GetMyDataFromGameManager();
				BroadcastMyName(-1);
				BroadcastMyCar(-1);
				BroadcastMyMinifig(-1);
				m_clientState = eNetClientStateLobby;
				m_timer = 0.0f;
				m_chat.m_playerId = gpNetworkManager->GetLocalPlayerGameID();
				return;
			}
		}

		break;
	case eNetClientStateLobby:
		m_chat.Update();
		return;
	case eNetClientStateLoading:
		if (CheckDataIsPresent(p_time) != 0) {
			LoadingComplete();
			m_clientState = eNetClientStateWaitStart;
			return;
		}

		break;
	case eNetClientStateRaceFinished:
		if (m_isHostLost != 0) {
			if (gpRaceData->m_raceType == tRaceTypeBattle) {
				gTheGameManager.m_pBattleManager->QuitBattle();
			}
			else {
				gTheGameManager.m_pRaceManager->QuitRace(1);
			}

			SendPingResponse();
			gTheGameManager.m_pMenuManager->PopMenu(1, 1);
			break;
		}

		int count = 0;
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_hasReported != 0) {
				count++;
			}
		}

		if ((gpRaceData->m_raceType == tRaceTypeBattle && count == m_numPlayers - 1) || count == m_numPlayers) {
			msg.m_type = 0xe;
			msg.m_value = 0;
			gpNetworkManager->TransmitMessage(&msg, 8, 0x13, 0, m_pool.GetTracker());
			m_clientState = eNetClientStateFinishSent;
			for (int i = 0; i < 8; i++) {
				m_players[i].m_hasReported = 0;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4940c0
void cNetworkControl::BroadcastMyName(int p_to)
{
	sNetMessage4 msg;
	int id = gpNetworkManager->GetLocalPlayerGameID();
	int index = FUN_inline_FindPlayer(id);
	msg.m_name = m_players[index].m_name;
	msg.m_flag = p_to != -1;
	gpNetworkManager->TransmitMessage(&msg, 0x1c, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494170
void cNetworkControl::BroadcastMyCar(int p_to)
{
	sNetMessage2 msg;
	msg.m_type = 2;
	int id = gpNetworkManager->GetLocalPlayerGameID();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_blob = m_players[index].m_bricks;
	gpNetworkManager->TransmitMessage(&msg, 0x2fc, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494220
void cNetworkControl::BroadcastMyMinifig(int p_to)
{
	sNetMessage3 msg;
	int id = gpNetworkManager->GetLocalPlayerGameID();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_vec = m_players[index].m_character;
	gpNetworkManager->TransmitMessage(&msg, 0x18, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x4942f0
void cNetworkControl::ReceiveRaceInformation(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 1;
	gpNetworkManager->TransmitMessage(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494330
void cNetworkControl::SendRaceInfo(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 2;
	gpNetworkManager->TransmitMessage(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494370
void cNetworkControl::RequestName(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 4;
	gpNetworkManager->TransmitMessage(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x4943b0
void cNetworkControl::ServerStartingPreRace()
{
	if (m_serverState == eNetServerStateLobby) {
		sNetMessage29 msg;
		msg.m_type = 0x15;
		msg.m_value = 0;
		gpNetworkManager->TransmitMessage(&msg, 8, 0xb, 0, m_pool.GetTracker());
		for (int i = 0; i < 8; i++) {
			m_players[i].m_isAwaitingResponse = 1;
			m_players[i].m_responseTime = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x494420
void cNetworkControl::ServerStartingRace()
{
	int count;
	int ids[8];
	sNetMessage16 msg;
	cNetworkManager* net = gpNetworkManager;
	net->GetActiveGameIDs(ids, &count);
	int n = FloatToInt((cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 10.0f);
	int i;
	for (int k = 0; k < n; k++) {
		for (int j = 0; j < count - 1; j++) {
			float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
			if (r > 0.5f) {
				int a = ids[j];
				int b = ids[j + 1];
				ids[j + 1] = a;
				ids[j] = b;
			}
		}
	}

	cMDTimer* clock = gpTimer();
	int timer = clock->GetTimeInMilliSeconds();
	float maxTime = 0.0f;
	for (i = 0; i < count; i++) {
		int index = FUN_inline_FindPlayer(ids[i]);
		if (maxTime < m_players[index].m_responseTime) {
			maxTime = m_players[index].m_responseTime;
		}
	}

	int frameMs = gpControlInterface->m_ticksPerFrame * 1000 / gpControlInterface->m_rate - 5;
	maxTime = maxTime / (float) frameMs;
	msg.m_type = 0x16;
	int frames = FloatToInt(maxTime);
	int delay = frames + 5;
	msg.m_frames = delay;
	msg.m_trackID = m_trackID;
	msg.m_raceType = m_raceType;
	msg.m_worldID = m_worldID;
	msg.m_laps = m_laps;
	msg.m_count = count;
	if (msg.m_raceType == tRaceTypeLeague) {
		msg.m_numRecs = m_numRecs;
		for (i = 0; i < m_numRecs; i++) {
			msg.m_recsA[i] = m_leagueWorldIDs[i];
			msg.m_recsB[i] = m_leagueTrackIDs[i];
			msg.m_recsC[i] = m_leagueNumLaps[i];
		}

		msg.m_laps = m_leagueNumLaps[0];
	}

	for (i = 0; i < count; i++) {
		msg.m_ids[i] = ids[i];
	}

	msg.m_timer = timer;
	gpNetworkManager->TransmitMessage(&msg, 0xbc, 0xb, ids[0], m_pool.GetTracker());
}

// Drops the players that have been missing from the controller sync's list for more than two seconds
// and adds the ones that have appeared.
// FUNCTION: LEGORACERS2 0x494670
void cNetworkControl::MaintainPlayerData(float p_time)
{
	if (m_clientState == 7 || m_serverState == 5 || m_clientState == eNetClientStateWaitSync || m_serverState == eNetServerStateSyncCountdown) {
		return;
	}

	int ids[8];
	int i;
	gpNetworkManager->GetActiveGameIDs(ids, &m_numPlayers);

	if (m_clientState >= eNetClientStateLobby || m_serverState >= eNetServerStateLobby) {
		for (int slot = 0; slot < 8; slot++) {
			sNetPlayer* player = &m_players[slot];
			int id = player->m_id;
			int found = 0;
			if (id < 0) {
				continue;
			}

			for (i = 0; i < m_numPlayers; i++) {
				if (ids[i] == id) {
					found = 1;
				}
			}

			if (!found) {
				if ((player->m_missingTime = p_time + player->m_missingTime) > k_unk0x5342b8) {
					if (id == gpNetworkManager->GetHostPlayerGameID() && m_mode == eNetControlModeClient) {
						if (m_clientState == eNetClientStateLobby) {
							SendPingResponse();
							gTheGameManager.m_pMenuManager->PopMenu(1, 1);
							sPoint pos(0.5f, 0.5f);
							FUN_inline_SecondaryManager()->m_pMessageBox->Begin(0x10c, pos, 0.8f);
							m_timer = 5.0f;
						}
						else {
							for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
								if (gpRaceData->m_pRacer[i]->m_racerControl == tRacerControlNetwork) {
									gpRaceData->m_pRacer[i]->SetRacerControl(tRacerControlComputer);
								}
							}

							m_isHostLost = 1;
							sPoint pos(0.5f, 0.5f);
							FUN_inline_SecondaryManager()->m_pMessageBox->Begin(0x10c, pos, 0.8f);
							m_timer = 5.0f;
						}
					}
					else if ((m_serverState < 7 || m_serverState >= 10) && (m_clientState < 9 || m_clientState >= 12)) {
						FILL_MEMORY(player, 0, 0x334, fillA);
						player->m_id = -1;
						player->m_isAwaitingResponse = 0;
						player->m_dropFrame = -1;
					}
				}
			}
			else {
				player->m_missingTime = 0.0f;
			}
		}
	}

	for (int n = 0; n < m_numPlayers; n++) {
		if (FUN_inline_FindPlayer(ids[n]) == -1) {
			for (i = 0; i < 8; i++) {
				if (m_players[i].m_id == -1) {
					FILL_MEMORY(&m_players[i], 0, 0x334, fillB);
					m_players[i].m_id = ids[n];
					m_players[i].m_isAwaitingResponse = 0;
					// The original stores -1 into the +0x2c field of slot n, not of the new slot.
					m_players[n].m_dropFrame = -1;
					i = 8;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4949a0
int cNetworkControl::CheckDataIsPresent(float p_time)
{
	int result = 0;
	m_countdown = m_countdown - p_time;
	if (m_countdown < 0.0f) {
		result = 1;
		m_countdown = k_unk0x5342b8;
		for (int i = 0; i < 8; i++) {
			sNetPlayer* player = &m_players[i];
			int id = player->m_id;
			if (id != -1) {
				if (id != gpNetworkManager->GetLocalPlayerGameID()) {
					if ((player->m_flags & 1) == 0) {
						ReceiveRaceInformation(id);
						result = 0;
					}

					if ((player->m_flags & 2) == 0) {
						SendRaceInfo(id);
						result = 0;
					}

					if ((player->m_flags & 4) == 0) {
						RequestName(id);
						result = 0;
					}
				}
			}
		}

	}

	return result;
}

// FUNCTION: LEGORACERS2 0x494a50
void cNetworkControl::LoadingComplete()
{
	sNetMessage29 msg;
	msg.m_type = 0xc;
	msg.m_value = 0;
	cRandom* random = cRandom::GetRandomWrapper();
	int seed = m_randomSeed;
	random->m_criticalFloatSeed = seed;
	random->m_criticalIntSeed = seed;
	gpNetworkManager->TransmitMessage(&msg, 8, 0x13, 0, m_pool.GetTracker());
	if (m_mode == eNetControlModeServer) {
		m_serverState = eNetServerStateSyncCountdown;
		m_countdown = 5.0f;
		return;
	}

	m_clientState = eNetClientStateWaitSync;
	m_countdown = 5.0f;
}

// FUNCTION: LEGORACERS2 0x494ae0
void cNetworkControl::BroadcastSyncPulse()
{
	sNetMessage29 msg;
	msg.m_type = 0x17;
	msg.m_value = 0;
	gpNetworkManager->TransmitMessage(&msg, 8, 0x4b, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494b20
void cNetworkControl::GetMyDataFromGameManager()
{
	int index = FUN_inline_FindPlayer(gpNetworkManager->GetLocalPlayerGameID());
	m_players[index].m_character = gpRaceData->m_racerData[0].m_character;
	m_players[index].m_bricks = gpRaceData->m_racerData[0].m_bricks;
	m_players[index].m_name = gpGameData->m_playerName[0];
	if (m_mode == eNetControlModeServer) {
		m_raceType = gpRaceData->m_raceType;
		m_trackID = gpRaceData->m_trackID;
		m_worldID = gpRaceData->m_worldID;
		m_laps = gpGameData->m_numberOfLapsPerTrack[gpRaceData->m_worldID * 5 + gpRaceData->m_trackID - 1];
		MyPrintf("Server thinks there are %d laps", m_laps);
		if (m_raceType == tRaceTypeLeague) {
			m_numRecs = gpRaceData->m_numLeagueRaces;
			for (int i = 0; i < m_numRecs; i++) {
				m_leagueNumLaps[i] = gpRaceData->m_leagueNumLaps[i];
				m_leagueWorldIDs[i] = gpRaceData->m_leagueWorldIDs[i];
				m_leagueTrackIDs[i] = gpRaceData->m_leagueTrackIDs[i];
			}

			m_laps = gpRaceData->m_leagueNumLaps[0];
		}
	}

	m_players[index].m_flags = 7;
}

// FUNCTION: LEGORACERS2 0x494cd0
sPlayerName* cNetworkControl::GetPlayerName(int p_index)
{
	if ((m_players[p_index].m_flags & 1) == 0 || p_index >= m_numPlayers) {
		return 0;
	}

	return &m_players[p_index].m_name;
}

// FUNCTION: LEGORACERS2 0x494d10
void cNetworkControl::NetworkRacerFinished(int p_id)
{
	int index = FUN_inline_FindPlayer(p_id);
	if (m_mode == eNetControlModeClient) {
		m_players[index].m_hasReported = 1;
	}

	if (p_id == gpNetworkManager->GetLocalPlayerGameID()) {
		if (m_mode == eNetControlModeServer) {
			m_serverState = eNetServerStateRaceFinished;
			return;
		}

		m_clientState = eNetClientStateRaceFinished;
	}
}

// FUNCTION: LEGORACERS2 0x494d80
int cNetworkControl::CanEndRace()
{
	int count = 0;
	int i;
	for (i = 0; i < 8; i++) {
		if (m_players[i].m_hasReported != 0) {
			count++;
		}
	}

	if (count != m_numPlayers - 1 && m_isHostLost == 0) {
		return 0;
	}

	for (i = 0; i < 8; i++) {
		m_players[i].m_hasReported = 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x494de0
void cNetworkControl::ThatsItManGameOverManGameOver()
{
	sNetMessage29 msg;
	msg.m_type = 0x1b;
	msg.m_value = 0;
	gpNetworkManager->TransmitMessage(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494e20
void cNetworkControl::LetsGoNextRaceDriverTypePeople()
{
	sNetMessage29 msg;
	msg.m_type = 0x1c;
	msg.m_value = 1;
	gpNetworkManager->TransmitMessage(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494e60
void cNetworkControl::IQuiteEnjoyedThatSoLetsDoItAgain()
{
	sNetMessage29 msg;
	msg.m_type = 0x1e;
	msg.m_value = 1;
	gpNetworkManager->TransmitMessage(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// SYNTHETIC: LEGORACERS2 0x493690
// cNetworkControl::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4ba270 FOLDED
void cNetworkControl::ShutDownObject()
{
	cObject::ShutDownObject();
}

