// DirectPlay networking, the part of cNetwork in the unit 0x4b13e0 - 0x4b2940 (strings "Network
// players", "Network sessions", "Network devices", "Network service providers", "DirectPlay
// service providers", "Temporary network devices", "UNINITIALISED"). Session management: provider
// / device / session enumeration, hosting and joining, the player table, and the service routine
// that drains the receive queue. The packet pool, send table, receive queue and the message
// handler are in network.cpp (0x4f2fb0 - 0x4f4910).
//
// 0x4b13e0 (jmp thunk) / 0x4b13f0: compiler-generated dynamic initialiser of this unit's copy of
// g_twoPi (0x653b48), from maths.h. Not annotated. 0x4b1400 (thunk) / 0x4b1410: dynamic initialiser
// of g_network (inline cNetwork constructor). 0x4b1d80 / 0x4b1d90 / 0x4b1da0: empty destructors of the
// function-local statics of FUN_004b19f0, registered with atexit.
#include "network.h"

#include "asmmem.h"
#include "maths.h"
#include "memmanager.h"

#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "ole32.lib")

// The application GUID passed to DirectPlay (EnumHosts / Host).
// Hand-written zero fill with the destination in a function-level local named zeroDst (it lives in
// memory, which also forces an ebp frame); same sequence as FUN_inline_ZeroMemory in rendergroupcache.h.
#define ZERO_ASM(p_size, p_label)                                                                      	{                                                                                                   		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, zeroDst               		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:             		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                    		__asm p_label##_done:                                                                           	}

// GLOBAL: LEGORACERS2 0x535bd8
const GUID g_appGuid = {0x69e5d608, 0x7fa4, 0x11d2, {0x90, 0xdc, 0x00, 0x40, 0x95, 0x03, 0xb8, 0xd0}};

// GLOBAL: LEGORACERS2 0x654768
cNetwork g_network;

// The pointer the controller code uses to reach the network object.
// GLOBAL: LEGORACERS2 0x549fbc
cControllerSync* g_unk0x549fbc = (cControllerSync*) &g_network;

// Address components DirectPlay needs for each service provider (function statics of FUN_004b19f0).
struct sNetParamsTcp {
	sNetParamsTcp() : m_port(L"port", 2) {}
	~sNetParamsTcp() {}

	sNetAddrParam m_port;
};

struct sNetParamsSerial {
	sNetParamsSerial()
		: m_device(L"device", 3), m_baud(L"baud", 2), m_flowControl(L"flowcontrol", 1), m_parity(L"parity", 1),
		  m_stopBits(L"stopbits", 1)
	{
	}
	~sNetParamsSerial() {}

	sNetAddrParam m_device;
	sNetAddrParam m_baud;
	sNetAddrParam m_flowControl;
	sNetAddrParam m_parity;
	sNetAddrParam m_stopBits;
};

struct sNetParamsModem {
	sNetParamsModem()
		: m_device(L"device", 3), m_baud(L"baud", 2), m_flowControl(L"flowcontrol", 1), m_parity(L"parity", 1),
		  m_stopBits(L"stopbits", 1), m_phoneNumber(L"phonenumber", 1)
	{
	}
	~sNetParamsModem() {}

	sNetAddrParam m_device;
	sNetAddrParam m_baud;
	sNetAddrParam m_flowControl;
	sNetAddrParam m_parity;
	sNetAddrParam m_stopBits;
	sNetAddrParam m_phoneNumber;
};

// FUNCTION: LEGORACERS2 0x4b14e0
void cNetwork::FUN_004b14e0(tNetPlayerGone p_callback)
{
	m_playerGone = p_callback;
}

// FUNCTION: LEGORACERS2 0x4b14f0
void cNetwork::FUN_004b14f0(int p_value)
{
	m_gameFlag = p_value;
}

// FUNCTION: LEGORACERS2 0x4b1500
int cNetwork::FUN_004b1500()
{
	return m_gameFlag;
}

// FUNCTION: LEGORACERS2 0x4b1510
int cNetwork::FUN_004b1510()
{
	return m_state;
}

// FUNCTION: LEGORACERS2 0x4b1520
int cNetwork::FUN_004b1520()
{
	return m_enabled;
}

// FUNCTION: LEGORACERS2 0x4b1530
void cNetwork::FUN_004b1530(int p_value)
{
	m_waitPlayer = 0;
	m_enabled = p_value;
}

// Allocates the tables, creates the DirectPlay peer and lobby objects and enumerates the service
// providers.
// FUNCTION: LEGORACERS2 0x4b1550
int cNetwork::FUN_004b1550(sNetInit* p_init, void* p_callback)
{
	DPNHANDLE connection = 0;
	cMemManager* memManager;

	m_maxPlayers = p_init->m_maxPlayers;
	m_maxSessions = p_init->m_maxSessions;
	m_maxDevices = p_init->m_maxDevices;
	m_maxProviders = p_init->m_maxProviders;
	m_callback = p_callback;
	memManager = cMemManager::GetInstance();
	m_players = (sNetPlayer*) memManager->Alloc(m_maxPlayers * sizeof(sNetPlayer), "Network players");
	memManager = cMemManager::GetInstance();
	m_sessions = (sNetSession*) memManager->Alloc(m_maxSessions * sizeof(sNetSession), "Network sessions");
	memManager = cMemManager::GetInstance();
	m_devices = (sNetDevice*) memManager->Alloc(m_maxDevices * sizeof(sNetDevice), "Network devices");
	memManager = cMemManager::GetInstance();
	m_providers = (sNetProvider*) memManager->Alloc(m_maxProviders * sizeof(sNetProvider), "Network service providers");
	m_pool.FUN_004f3820(p_init->m_poolA, p_init->m_poolB, p_init->m_poolC);
	m_queue.FUN_004f3e70(p_init->m_queueSize);
	m_sends.FUN_004f3b40(p_init->m_sendEntries);

	if (CoCreateInstance(CLSID_DirectPlay8Peer, NULL, CLSCTX_INPROC_SERVER, IID_IDirectPlay8Peer, (LPVOID*) &m_peer) != 0) {
		return 0;
	}
	if (CoCreateInstance(CLSID_DirectPlay8LobbiedApplication, NULL, CLSCTX_INPROC_SERVER,
						 IID_IDirectPlay8LobbiedApplication, (LPVOID*) &m_lobby) != 0) {
		return 0;
	}
	if (m_peer->Initialize(NULL, FUN_004f2fd0, 0) != 0) {
		return 0;
	}
	if (m_lobby->Initialize(NULL, FUN_004f2ff0, &connection, 0) != 0) {
		return 0;
	}

	m_lobbied = connection != 0;
	m_handles.FUN_004f4870();
	m_waitPlayer = 0;
	return FUN_004b19f0();
}

// FUNCTION: LEGORACERS2 0x4b1700
void cNetwork::FUN_004b1700()
{
	cMemManager* memManager;

	if (m_lobby != 0) {
		m_lobby->Close(0);
		m_lobby->Release();
		m_lobby = 0;
	}

	if (m_peer != 0) {
		m_queue.FUN_004f3eb0();
		m_sends.FUN_004f3ba0(m_peer);
		m_pool.FUN_004f3930();
		FUN_004b2340();
		if (m_addrB != 0) {
			m_addrB->Release();
			m_addrB = 0;
		}
		if (m_addrA != 0) {
			m_addrA->Release();
			m_addrA = 0;
		}
		m_peer->Release();
		m_peer = 0;
	}

	if (m_providers != 0) {
		memManager = cMemManager::GetInstance();
		memManager->Free(m_providers);
		m_providers = 0;
	}
	if (m_players != 0) {
		memManager = cMemManager::GetInstance();
		memManager->Free(m_players);
		m_players = 0;
	}
	if (m_sessions != 0) {
		memManager = cMemManager::GetInstance();
		memManager->Free(m_sessions);
		m_sessions = 0;
	}
	if (m_devices != 0) {
		memManager = cMemManager::GetInstance();
		memManager->Free(m_devices);
		m_devices = 0;
	}
}

// Claims the next free player slot; 0 when the table is full.
// FUNCTION: LEGORACERS2 0x4b17e0
sNetPlayer* cNetwork::FUN_004b17e0()
{
	int index = m_numPlayers;

	if (index >= m_maxPlayers) {
		return 0;
	}
	sNetPlayer* player = &m_players[index];
	m_numPlayers = index + 1;
	return player;
}

// Finds the player with DirectPlay id p_dpnid.
// FUNCTION: LEGORACERS2 0x4b1810
sNetPlayer* cNetwork::FUN_004b1810(int p_dpnid)
{
	int i = 0;

	if (0 < m_numPlayers) {
		sNetPlayer* player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_dpnid == p_dpnid) {
				return &m_players[i];
			}
		}
	}
	return 0;
}

// Removes the player with DirectPlay id p_dpnid, telling the game how far its input got.
// FUNCTION: LEGORACERS2 0x4b1850
void cNetwork::FUN_004b1850(int p_dpnid)
{
	int i = 0;
	sNetPlayer* player;

	if (0 < m_numPlayers) {
		player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_dpnid == p_dpnid) {
				goto found;
			}
		}
	}
	return;

found:
	player = &m_players[i];
	if (player == m_waitPlayer) {
		m_waitPlayer = 0;
	}

	if (m_playerGone != 0) {
		unsigned int latest = 0;
		volatile unsigned int* seq = &player->m_seqA[63];
		int n = 0x40;
		do {
			if ((latest < *seq) && (*seq != 0xffffffff)) {
				latest = *seq;
			}
			n--;
			seq--;
		} while (n != 0);
		m_playerGone(player->m_playerId, latest);
	}

	if (i < m_numPlayers - 1) {
		do {
			i++;
			m_players[i - 1] = m_players[i];
		} while (i < m_numPlayers - 1);
	}
	m_numPlayers--;
}

// Claims the next free session slot; 0 when the table is full.
// FUNCTION: LEGORACERS2 0x4b1910
sNetSession* cNetwork::FUN_004b1910()
{
	if (m_numSessions < m_maxSessions) {
		m_sessions[m_numSessions].m_host = 0;
		m_sessions[m_numSessions].m_device = 0;
		int index = m_numSessions;
		m_numSessions = index + 1;
		return &m_sessions[index];
	}
	return 0;
}

// Removes a session from the list, releasing its addresses.
// FUNCTION: LEGORACERS2 0x4b1960
void cNetwork::FUN_004b1960(sNetSession* p_session)
{
	int i = 0;

	if (0 < m_numSessions) {
		sNetSession* session = m_sessions;
		for (; i < m_numSessions; i++, session++) {
			if (session == p_session) {
				goto found;
			}
		}
	}
	return;

found:
	if (m_sessions[i].m_host != 0) {
		m_sessions[i].m_host->Release();
	}
	if (m_sessions[i].m_device != 0) {
		m_sessions[i].m_device->Release();
	}

	if (i < m_numSessions - 1) {
		do {
			i++;
			m_sessions[i - 1] = m_sessions[i];
		} while (i < m_numSessions - 1);
	}
	m_numSessions--;
}

// Enumerates the DirectPlay service providers into m_providers and attaches the address
// components each kind needs.
// FUNCTION: LEGORACERS2 0x4b19f0
int cNetwork::FUN_004b19f0()
{
	DWORD size = 0;
	DWORD count = 0;

	int result = m_peer->EnumServiceProviders(NULL, NULL, NULL, &size, &count, 0);
	if ((result != 0) && (result != DPNERR_BUFFERTOOSMALL)) {
		return 0;
	}

	cMemManager* memManager = cMemManager::GetInstance();
	DPN_SERVICE_PROVIDER_INFO* buffer =
		(DPN_SERVICE_PROVIDER_INFO*) memManager->FUN_004a40d0(size, "DirectPlay service providers");
	result = m_peer->EnumServiceProviders(NULL, NULL, buffer, &size, &count, 0);
	if (result != 0) {
		cMemManager::GetInstance()->Free(buffer);
		return 0;
	}

	if ((int) count > m_maxProviders) {
		count = m_maxProviders;
	}
	m_numProviders = count;

	sNetProvider* provider = m_providers;
	DPN_SERVICE_PROVIDER_INFO* info = buffer;
	int i = 0;
	if (0 < (int) count) {
		do {
			provider->m_guid = info->guid;
			WideCharToMultiByte(0, 0, info->pwszName, -1, provider->m_name, 0x7f, NULL, NULL);

			if (memcmp(&info->guid, &CLSID_DP8SP_TCPIP, sizeof(GUID)) == 0) {
				static sNetParamsTcp s_tcp;
				provider->m_type = 0;
				provider->m_numParams = 1;
				provider->m_params = &s_tcp.m_port;
			} else if (memcmp(&info->guid, &CLSID_DP8SP_IPX, sizeof(GUID)) == 0) {
				provider->m_type = 1;
				provider->m_numParams = 0;
				provider->m_params = 0;
			} else if (memcmp(&info->guid, &CLSID_DP8SP_SERIAL, sizeof(GUID)) == 0) {
				static sNetParamsSerial s_serial;
				provider->m_type = 2;
				provider->m_numParams = 5;
				provider->m_params = &s_serial.m_device;
			} else if (memcmp(&info->guid, &CLSID_DP8SP_MODEM, sizeof(GUID)) == 0) {
				static sNetParamsModem s_modem;
				provider->m_type = 3;
				provider->m_numParams = 6;
				provider->m_params = &s_modem.m_device;
			} else {
				provider->m_type = 4;
				provider->m_numParams = 0;
				provider->m_params = 0;
			}

			i++;
			info++;
			provider++;
		} while (i < m_numProviders);
	}

	cMemManager::GetInstance()->Free(buffer);
	return 1;
}

// Enumerates the network devices (adapters) of a service provider into m_devices.
// FUNCTION: LEGORACERS2 0x4b1db0
int cNetwork::FUN_004b1db0(int p_provider)
{
	DWORD size = m_maxDevices << 5;
	DWORD count;
	void* buffer;
	char* dst;
	int offset;
	int i;

	cMemManager* mm = cMemManager::GetInstance();
	buffer = mm->FUN_004a40d0(size, "Temporary network devices");
	if (m_peer->EnumServiceProviders(&m_providers[p_provider].m_guid, NULL, (DPN_SERVICE_PROVIDER_INFO*) buffer, &size,
									 &count, 0) != 0) {
		cMemManager::GetInstance()->Free(buffer);
		return 0;
	}

	i = 0;
	m_numDevices = count;
	if (0 < (int) count) {
		offset = 0;
		p_provider = (int) buffer + 0x14;
		do {
			dst = (char*) m_devices + offset;
			COPY_ASM(dst, (char*) p_provider - 0x10, 0x10, copyGuid);
			WideCharToMultiByte(0, 0, *(LPCWSTR*) p_provider, -1, (char*) m_devices + offset + 0x10, 0x7f, NULL, NULL);
			i++;
			offset += sizeof(sNetDevice);
			p_provider += sizeof(DPN_SERVICE_PROVIDER_INFO);
		} while (i < m_numDevices);
	}

	cMemManager::GetInstance()->Free(buffer);
	return 1;
}

// Starts enumerating sessions on the selected provider (results arrive as messages).
// FUNCTION: LEGORACERS2 0x4b1ee0
void cNetwork::FUN_004b1ee0()
{
	DPN_APPLICATION_DESC desc;
	void* zeroDst;

	FUN_004b1f80();
	zeroDst = &desc;
	ZERO_ASM(0x48, zeroA);
	desc.dwSize = sizeof(DPN_APPLICATION_DESC);
	desc.guidApplication = g_appGuid;
	m_enumCounter++;
	m_numSessions = 0;
	m_peer->EnumHosts(&desc, m_addrA, m_addrB, NULL, 0, -1, 0, -1, (void*) m_enumCounter, &m_enumHandle, 0);
}

// Stops the session enumeration.
// FUNCTION: LEGORACERS2 0x4b1f80
void cNetwork::FUN_004b1f80()
{
	if (m_enumHandle != 0) {
		m_peer->CancelAsyncOperation(m_enumHandle, DPNCANCEL_ENUM);
		m_enumHandle = 0;
	}
}

// Selects a service provider and validates the connection settings for it.
// FUNCTION: LEGORACERS2 0x4b1fa0
int cNetwork::FUN_004b1fa0(int p_provider, int p_count, char** p_values)
{
	char text[0x104];

	if (p_provider >= m_numProviders) {
		return 0;
	}
	m_selectedProvider = p_provider;
	sNetProvider* provider = &m_providers[p_provider];

	if (CoCreateInstance(CLSID_DirectPlay8Address, NULL, CLSCTX_INPROC_SERVER, IID_IDirectPlay8Address, (LPVOID*) &m_addrA) != 0) {
		return 0;
	}
	if (CoCreateInstance(CLSID_DirectPlay8Address, NULL, CLSCTX_INPROC_SERVER, IID_IDirectPlay8Address, (LPVOID*) &m_addrB) != 0) {
		return 0;
	}
	if (m_addrA->SetSP(&provider->m_guid) != 0) {
		return 0;
	}
	if (m_addrB->SetSP(&provider->m_guid) != 0) {
		return 0;
	}
	if (p_count != provider->m_numParams) {
		return 0;
	}

	int i = 0;
	if (0 < provider->m_numParams) {
		sNetAddrParam* param = provider->m_params;
		int offset = 0;
		do {
			switch (*(int*) ((char*) provider->m_params + offset + 0x200)) {
			case 1:
				strcpy(text, *p_values);
				break;
			case 2:
				atoi(*p_values);
				break;
			case 3:
				if (atoi(*p_values) >= m_numDevices) {
					return 0;
				}
			}
			i++;
			offset += sizeof(sNetAddrParam);
			p_values++;
		} while (i < provider->m_numParams);
	}
	return 1;
}

// Hosts a session called p_name on the selected provider.
// FUNCTION: LEGORACERS2 0x4b2160
int cNetwork::FUN_004b2160(const char* p_name)
{
	WCHAR playerName[24];
	DPN_PLAYER_INFO info;
	DPN_APPLICATION_DESC desc;
	WCHAR sessionName[256];
	void* zeroDst;

	if (m_selectedProvider == -1) {
		return 0;
	}

	zeroDst = &info;
	ZERO_ASM(0x18, zeroA);
	info.dwSize = sizeof(DPN_PLAYER_INFO);
	info.dwInfoFlags = DPNINFO_NAME;
	MultiByteToWideChar(0, 0, "UNINITIALISED", -1, playerName, 0x2f);
	info.pwszName = playerName;
	if (m_peer->SetPeerInfo(&info, 0, 0, DPNSETPEERINFO_SYNC) != 0) {
		return 0;
	}

	zeroDst = &desc;
	ZERO_ASM(0x48, zeroB);
	desc.guidApplication = g_appGuid;
	desc.dwSize = sizeof(DPN_APPLICATION_DESC);
	desc.dwMaxPlayers = m_maxPlayers;
	MultiByteToWideChar(0, 0, p_name, -1, sessionName, 0x1ff);
	desc.pwszSessionName = sessionName;
	if (m_peer->Host(&desc, &m_addrB, 1, NULL, NULL, NULL, 0) != 0) {
		return 0;
	}
	m_state = 2;
	m_gameFlag = 0;
	return 1;
}

// Joins the p_session'th enumerated session.
// FUNCTION: LEGORACERS2 0x4b22c0
int cNetwork::FUN_004b22c0(int p_session)
{
	FUN_004b1f80();
	if (m_selectedProvider == -1) {
		return 0;
	}
	if (p_session >= m_numSessions) {
		return 0;
	}

	sNetSession* session = &m_sessions[p_session];
	HRESULT result = m_peer->Connect(&session->m_desc, session->m_host, session->m_device, NULL, NULL, NULL, 0, NULL, NULL,
									 &m_connectHandle, 0);
	if (result != DPNSUCCESS_PENDING) {
		return 0;
	}
	m_state = 1;
	return 1;
}

// Leaves the session.
// FUNCTION: LEGORACERS2 0x4b2340
int cNetwork::FUN_004b2340()
{
	m_state = 0;
	if (m_peer->Close(0) != 0) {
		return 0;
	}
	m_gameFlag = 0;
	return 1;
}

// Terminates the session for everybody (host), then re-initialises the peer.
// FUNCTION: LEGORACERS2 0x4b2370
int cNetwork::FUN_004b2370()
{
	m_state = 0;
	if (m_peer->TerminateSession(NULL, 0, 0) != 0) {
		return 0;
	}
	if (m_peer->Close(0) != 0) {
		return 0;
	}
	if (m_peer->Initialize(NULL, FUN_004f2fd0, 0) != 0) {
		return 0;
	}
	m_gameFlag = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4b23e0
int cNetwork::FUN_004b23e0()
{
	if (m_peer->Close(0) != 0) {
		return 0;
	}
	return m_peer->Initialize(NULL, FUN_004f2fd0, 0) == 0;
}

// Service routine, called every frame: handles the queued DirectPlay messages and sends the
// pending state.
// FUNCTION: LEGORACERS2 0x4b2410
int cNetwork::FUN_004b2410()
{
	sNetEvent* event;

	int result = m_queue.FUN_004f40d0(&event);
	while (result == 1) {
		FUN_004f3100(event);
		result = m_queue.FUN_004f40d0(&event);
	}
	m_handles.FUN_004f48c0();
	m_sends.FUN_004f3dd0();
	return 1;
}

// Copies the device names (0x80 bytes each).
// FUNCTION: LEGORACERS2 0x4b2470
int cNetwork::FUN_004b2470(char* p_names, int* p_count)
{
	int count = m_numDevices;
	if (*p_count <= m_numDevices) {
		count = *p_count;
	}
	*p_count = count;

	int i = 0;
	if (0 < count) {
		int offset = 0;
		do {
			strcpy(p_names, (char*) m_devices + offset + 0x10);
			offset += sizeof(sNetDevice);
			i++;
			if (*p_count <= i) {
				break;
			}
			p_names += 0x80;
		} while (1);
	}
	return m_numDevices <= *p_count;
}

// Copies the provider names and types.
// FUNCTION: LEGORACERS2 0x4b24f0
int cNetwork::FUN_004b24f0(sNetProviderInfo* p_out, int* p_count)
{
	int count = m_numProviders;
	if (*p_count <= m_numProviders) {
		count = *p_count;
	}
	*p_count = count;

	int i = 0;
	if (0 < count) {
		int offset = 0;
		do {
			strcpy(p_out->m_name, (char*) m_providers + offset + 0x10);
			p_out->m_type = *(int*) ((char*) m_providers + offset + 0x90);
			i++;
			offset += sizeof(sNetProvider);
			p_out++;
		} while (i < *p_count);
	}
	return m_numProviders <= *p_count;
}

// Copies the session list (names, max players, current players); the message handler updates it
// from another thread, hence the lock.
// FUNCTION: LEGORACERS2 0x4b2580
int cNetwork::FUN_004b2580(sNetSessionInfo* p_out, int* p_count)
{
	while (m_listLock == 1) {
	}
	m_listLock = 1;

	int count = m_numSessions;
	if (*p_count <= m_numSessions) {
		count = *p_count;
	}
	*p_count = count;

	int i = 0;
	if (0 < count) {
		int offset = 0;
		do {
			strcpy(p_out->m_name, (char*) m_sessions + offset + 0x50);
			p_out->m_maxPlayers = *(int*) ((char*) m_sessions + offset + 0x28);
			p_out->m_numPlayers = *(int*) ((char*) m_sessions + offset + 0x2c);
			p_out->m_unk0x88 = 0;
			i++;
			p_out++;
			offset += sizeof(sNetSession);
		} while (i < *p_count);
	}
	m_listLock = 0;
	return m_numSessions <= *p_count;
}

// DirectPlay id of the player with game player id p_id.
// FUNCTION: LEGORACERS2 0x4b2670
int cNetwork::FUN_004b2670(int p_id)
{
	int i = 0;

	if (0 < m_numPlayers) {
		sNetPlayer* player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_playerId == p_id) {
				return m_players[i].m_dpnid;
			}
		}
	}
	return 0;
}

// DirectPlay id of the host player.
// FUNCTION: LEGORACERS2 0x4b26b0
int cNetwork::FUN_004b26b0()
{
	int i = 0;

	if (0 < m_numPlayers) {
		sNetPlayer* player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_isHost == 1) {
				return m_players[i].m_dpnid;
			}
		}
	}
	return 0;
}

// The local player's entry (the one with DirectPlay id m_localDpnid).
// FUNCTION: LEGORACERS2 0x4b26f0
sNetPlayer* cNetwork::FUN_004b26f0()
{
	int i = 0;

	if (0 < m_numPlayers) {
		sNetPlayer* player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_dpnid == m_localDpnid) {
				return &m_players[i];
			}
		}
	}
	return 0;
}

// Sets the local player's name.
// FUNCTION: LEGORACERS2 0x4b2730
void cNetwork::FUN_004b2730(char* p_name)
{
	sNetPlayer* player = FUN_004b26f0();

	if ((player != 0) && (p_name != 0)) {
		if (strlen(p_name) > 0x1f) {
			p_name[0x1f] = 0;
		}
		strcpy(player->m_name, p_name);
	}
}

// Sets the game player id of the player with DirectPlay id p_dpnid.
// FUNCTION: LEGORACERS2 0x4b2790
void cNetwork::FUN_004b2790(int p_dpnid, int p_id)
{
	int i = 0;

	if (0 < m_numPlayers) {
		int offset = 0;
		do {
			sNetPlayer* player = (sNetPlayer*) ((char*) m_players + offset);
			if (player->m_dpnid == p_dpnid) {
				player->m_playerId = p_id;
			}
			i++;
			offset += sizeof(sNetPlayer);
		} while (i < m_numPlayers);
	}
}

// Local player's game player id.
// FUNCTION: LEGORACERS2 0x4b27d0
int cNetwork::FUN_004b27d0()
{
	sNetPlayer* player = FUN_004b26f0();

	if (player != 0) {
		return player->m_playerId;
	}
	return (int) player;
}

// Local player's DirectPlay id.
// FUNCTION: LEGORACERS2 0x4b27e0
int cNetwork::FUN_004b27e0()
{
	return m_localDpnid;
}

// Host's game player id.
// FUNCTION: LEGORACERS2 0x4b27f0
int cNetwork::FUN_004b27f0()
{
	int i = 0;

	if (0 < m_numPlayers) {
		sNetPlayer* player = m_players;
		for (; i < m_numPlayers; i++, player++) {
			if (player->m_isHost == 1) {
				return m_players[i].m_playerId;
			}
		}
	}
	return 0;
}

// Copies out the game player ids of all players.
// FUNCTION: LEGORACERS2 0x4b2830
void cNetwork::FUN_004b2830(int* p_ids, int* p_count)
{
	int i = 0;

	*p_count = m_numPlayers;
	if (0 < m_numPlayers) {
		int offset = 0;
		do {
			i++;
			int* id = &((sNetPlayer*) ((char*) m_players + offset))->m_playerId;
			offset += sizeof(sNetPlayer);
			*p_ids = *id;
			p_ids++;
		} while (i < m_numPlayers);
	}
}

// Attaches a controller record to the player with game id p_id; the record is remote unless it is the local player's.
// FUNCTION: LEGORACERS2 0x4b2870
void cNetwork::FUN_004b2870(int p_id, cControllerRecord* p_record)
{
	int i = 0;

	if (0 < m_numPlayers) {
		int offset = 0;
		do {
			sNetPlayer* player = (sNetPlayer*) (offset + (char*) m_players);
			if (player->m_playerId == p_id) {
				player->m_record = p_record;
				if (p_id != FUN_004b27d0()) {
					p_record->m_unk0x178 = 1;
				} else {
					p_record->m_unk0x178 = 0;
				}
			}
			i++;
			offset += sizeof(sNetPlayer);
		} while (i < m_numPlayers);
	}
}

// Send queue statistics for the host connection.
// FUNCTION: LEGORACERS2 0x4b28e0
sNetStats* cNetwork::FUN_004b28e0(sNetStats* p_out)
{
	DWORD messages = 0;
	DWORD bytes = 0;

	m_peer->GetSendQueueInfo(m_localDpnid, &messages, &bytes, 0);
	p_out->m_sendMessages = messages;
	p_out->m_sendBytes = bytes;
	p_out->m_queued = m_queue.m_count;
	p_out->m_queuedBytes = m_queue.m_used - m_queue.m_skipped;
	return p_out;
}
