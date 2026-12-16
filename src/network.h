#ifndef NETWORK_H
#define NETWORK_H

#include <windows.h>
#include <dplay8.h>
#include <dplobby8.h>
#include <wchar.h>

#include "controller.h"

// DirectPlay networking (0x4f2fb0 - 0x4f4910). The network object NetworkManager (class cNetworkManager,
// vtable 0x535be8) is split over two units: the rest of the class is at 0x4b13e0 - 0x4b2940 (netsession.cpp).
// PS2 names (op151): the class is PS2 cNetworkManager (Network.cpp; its 34-slot vtable __vt__15cNetworkManager has
// exactly these virtuals in this order), the object is PS2 NetworkManager and gpNetworkManager points at it (both in
// PS2 Network.cpp). On PS2 the class has no members and every virtual is an empty stub (no network on PS2); the
// PC build has one vtable and one vptr store for it, so there is no separate base class here. The 34 virtual names
// are PS2's; the other methods are named from behaviour (UNSURE-NAME).

// UNSURE-NAME: the session state m_state (GetConnectionStatus).
enum eNetSessionState { tSessionNone = 0, tSessionJoining = 1, tSessionHosting = 2 };

// Event passed to the message handler.
struct sNetEvent {
	void* m_context;    // 0x00
	DWORD m_type;       // 0x04
	void* m_message;    // 0x08
	int m_size;         // 0x0c
	int m_flag;         // 0x10
};

// SIZE 0x0c: one slot of the packet pool.
struct sNetPoolSlot {
	sNetPoolSlot()
	{
		m_data = 0;
		m_inUse = 0;
		m_size = 0;
	}

	char* m_data;
	int m_inUse;
	int m_size;
};

// Pool of send buffers ("Network packets") in three size classes.
// SIZE 0x2c
class cNetPacketPool {
public:
	void Initialise(unsigned int p_a, int p_b, int p_c);
	void Shutdown();
	char* CreatePacket(const void* p_data, unsigned int p_size);
	char* AllocateSlot(int p_size);
	void FreePacket(short p_id, int p_unused);

	volatile int m_lock;      // 0x00
	char* m_buffer;           // 0x04
	sNetPoolSlot* m_slots;    // 0x08
	int m_numSlots;           // 0x0c
	int m_sizeA;              // 0x10
	int m_sizeB;              // 0x14
	int m_sizeC;              // 0x18
	int m_numA;               // 0x1c
	int m_numB;               // 0x20
	int m_numC;               // 0x24
	unsigned short m_nextId;  // 0x28
	short m_unk0x2a;          // 0x2a
};

// UNSURE-NAME: sNetSendEntry::m_state.
enum eNetSendState { tSendFree = 0, tSendPending = 1, tSendDone = 2, tSendFailed = 3, tSendSkipped = 4 };

// SIZE 0x10: one outstanding send.
struct sNetSendEntry {
	sNetSendEntry()
	{
		m_id = 0;
		m_handle = 0;
		m_state = 0;
	}

	void Cancel(IDirectPlay8Peer* p_peer);
	void Start(short p_id);

	short m_id;           // 0x00
	short m_unk0x02;      // 0x02
	DPNHANDLE m_handle;   // 0x04
	int m_state;          // 0x08 0 free, 1 pending, 2 done, 3 failed
	DWORD m_time;         // 0x0c
};

// Table of outstanding sends.
// SIZE 0x14
class cNetSendTable {
public:
	void Initialise(int p_count);
	void Shutdown(IDirectPlay8Peer* p_peer);
	sNetSendEntry* AddSend(short p_id);
	int CompleteSend(short p_id, int p_ok);
	int GetStatus(short p_id);
	void Release(short p_id);
	void ReleaseOldest();

	volatile int m_lock;       // 0x00
	sNetSendEntry* m_entries;  // 0x04
	int m_count;               // 0x08
	int m_used;                // 0x0c
	int m_limit;               // 0x10
};

// Queue of received messages ("Network receive buffer").
// SIZE 0x24
class cNetQueue {
public:
	void Initialise(int p_size);
	void Shutdown();
	int Reserve(int p_amount, int* p_total);
	int Push(sNetEvent* p_message);
	int Pop(sNetEvent** p_message);

	volatile int m_lock;   // 0x00
	char* m_buffer;        // 0x04
	char* m_read;          // 0x08
	char* m_write;         // 0x0c
	char* m_end;           // 0x10
	int m_size;            // 0x14
	int m_used;            // 0x18
	int m_skipped;         // 0x1c
	int m_count;           // 0x20
};

// SIZE 0x140: DirectPlay send handles in use.
class cNetHandleTable {
public:
	void Clear();
	int* Allocate();
	void FreeFinished();

	int m_handle[64];             // 0x00 message ids (TransmitMessage out value)
	unsigned char m_used[64];     // 0x100
};

// Controller input packet, type -100.
struct sNetInputPacket {
	sNetInputPacket() : m_type(-100) {} // tPacketControlData (network.cpp)

	int m_type;
	int m_playerId;
	sRawInput m_state;
	unsigned int m_frame;
};

// A DirectPlay session member (cNetworkManager). Renamed from sNetPlayer: that name is the 0x334-byte game slot
// of gamenet.h (two definitions of one name, typeaudit ODR row; ta2).
// SIZE 0x250
struct sDpnPlayer {
	int m_dpnid;                     // 0x00 DirectPlay player id (DPNID)
	int m_playerId;                  // 0x04 game-level player id
	char m_name[0x20];               // 0x08
	int m_isHost;                    // 0x28 1 when the player is the host
	char m_unk0x2c[0x18];            // 0x2c
	cController* m_record;     // 0x44
	volatile unsigned int m_seqA[64]; // 0x48
	volatile unsigned int m_seqB[64]; // 0x148
	volatile int m_seqBIndex;        // 0x248
	volatile int m_seqAIndex;        // 0x24c

	// The newest frame number in a 64-entry sequence ring (0xffffffff = empty slot).
	unsigned int LatestSent() const
	{
		unsigned int latest = 0;
		unsigned int c = 0x3f;
		do {
			if (m_seqB[c] > latest && m_seqB[c] != 0xffffffff) {
				latest = m_seqB[c];
			}
		} while (c-- != 0);
		return latest;
	}
	// Whether the send history holds the frame (searched from the newest slot down). Members, not file-local
	// helpers (cln2): the network packet 0x4f4190 spells these ring operations out twice each, and as calls they are
	// the inline sites after its packet record that make it call SetAxis like the original.
	int WasSent(unsigned int p_frame) const
	{
		int n = 0x40;
		while (n--) {
			if (m_seqB[n] == p_frame) {
				return 1;
			}
		}
		return 0;
	}
	// Record a frame in the send / receive history (a ring of 64).
	void AddSent(unsigned int p_frame)
	{
		m_seqB[m_seqBIndex] = p_frame;
		m_seqBIndex++;
		if (m_seqBIndex == 0x40) {
			m_seqBIndex = 0;
		}
	}
	void AddReceived(unsigned int p_frame)
	{
		m_seqA[m_seqAIndex] = p_frame;
		m_seqAIndex++;
		if (m_seqAIndex == 0x40) {
			m_seqAIndex = 0;
		}
	}
	unsigned int LatestReceived() const
	{
		unsigned int latest = 0;
		unsigned int c = 0x3f;
		do {
			if (m_seqA[c] > latest && m_seqA[c] != 0xffffffff) {
				latest = m_seqA[c];
			}
		} while (c-- != 0);
		return latest;
	}
};

// UNSURE-NAME: sNetAddrParam::m_type (what SelectServiceProvider does with the value).
enum eNetAddrParamType { tNetAddrParamString = 1, tNetAddrParamNumber = 2, tNetAddrParamDevice = 3 };

// UNSURE-NAME: sNetProvider::m_type, from the DirectPlay service provider CLSIDs.
enum eNetProviderType {
	tNetProviderTcpIp = 0,
	tNetProviderIpx = 1,
	tNetProviderSerial = 2,
	tNetProviderModem = 3,
	tNetProviderOther = 4
};

// Address component parameter of a service provider (the compound address keys the provider needs).
// SIZE 0x204
struct sNetAddrParam {
	sNetAddrParam(const WCHAR* p_key, int p_type)
	{
		m_type = p_type;
		wcscpy(m_key, p_key);
	}

	WCHAR m_key[256];  // 0x000
	int m_type;        // 0x200 eNetAddrParamType
};

// Service provider list entry. SIZE 0x9c
struct sNetProvider {
	GUID m_guid;                 // 0x00
	char m_name[0x80];           // 0x10
	int m_type;                  // 0x90 eNetProviderType
	sNetAddrParam* m_params;     // 0x94
	int m_numParams;             // 0x98
};

// Network device (adapter) list entry. SIZE 0x90
struct sNetDevice {
	GUID m_guid;                 // 0x00
	char m_name[0x80];           // 0x10
};

// Enumerated session ("Network sessions"). SIZE 0xd0
struct sNetSession {
	DPN_APPLICATION_DESC m_desc;      // 0x00 copy of the host's application description
	IDirectPlay8Address* m_host;      // 0x48 (released when the entry is removed)
	IDirectPlay8Address* m_device;    // 0x4c (released when the entry is removed)
	char m_name[0x80];                // 0x50
};

// What the game gets back from the session / provider lists.
struct sNetSessionInfo {  // SIZE 0x8c
	char m_name[0x80];
	int m_maxPlayers;
	int m_numPlayers;
	int m_unk0x88;
};

struct sNetProviderInfo {  // SIZE 0x84
	char m_name[0x80];
	int m_type;
};

struct sNetStats {  // filled in by GetStatistics
	DWORD m_sendMessages;
	DWORD m_sendBytes;
	int m_queued;
	int m_queuedBytes;
};

// Parameter block of cNetworkManager::Initialise.
struct sNetInit {
	int m_maxPlayers;     // 0x00
	int m_maxSessions;    // 0x04
	int m_maxDevices;     // 0x08
	int m_maxProviders;   // 0x0c
	int m_poolA;          // 0x10 packet pool: first size class
	int m_sendEntries;    // 0x14 outstanding send table size
	int m_poolB;          // 0x18
	int m_poolC;          // 0x1c
	int m_unk0x20;        // 0x20
	int m_queueSize;      // 0x24 receive queue size
};

typedef void(__cdecl* tNetPlayerGone)(int p_id, unsigned int p_lastSeq);

HRESULT WINAPI NetMessageHandler(PVOID p_context, DWORD p_type, PVOID p_message);
HRESULT WINAPI NetLobbyMessageHandler(PVOID p_context, DWORD p_type, PVOID p_message);

// The members of cNetworkManager live in this non-virtual base: the original's dynamic initialiser of
// NetworkManager (0x4b1410) stores the vftable after every member (core_brief A6). The offsets in the
// comments below are cNetworkManager's (the vtable pointer is at 0x00, the object is at 0x654768).
class cNetworkData {
public:
	cNetworkData()
	{
		m_selectedProvider = -1;
		m_peer = 0;
		m_lobby = 0;
		m_players = 0;
		m_numPlayers = 0;
		m_nextId = 0;
		m_lobbied = 0;
		m_state = tSessionNone;
		m_callback = 0;
		m_providers = 0;
		m_numProviders = 0;
		m_hostAddress = 0;
		m_deviceAddress = 0;
		m_enumHandle = 0;
		m_enumCounter = 0;
		m_connectHandle = 0;
		m_devices = 0;
		m_numDevices = 0;
		m_timeout = 0;
		m_pool.m_lock = 0;
		m_pool.m_buffer = 0;
		m_pool.m_slots = 0;
		m_pool.m_numSlots = 0;
		m_pool.m_nextId = 0x10;
		m_queue.m_lock = 0;
		m_queue.m_buffer = 0;
		m_queue.m_size = 0;
		m_queue.m_used = 0;
		m_queue.m_skipped = 0;
		m_queue.m_count = 0;
		m_sends.m_lock = 0;
		m_sends.m_entries = 0;
		m_sends.m_count = 0;
		m_sends.m_used = 0;
		m_listLock = 0;
		m_serverReady = 0;
	}

	IDirectPlay8Peer* m_peer;             // 0x04
	IDirectPlay8LobbiedApplication* m_lobby; // 0x08
	sDpnPlayer* m_players;                // 0x0c "Network players", 0x250 each
	int m_maxPlayers;                     // 0x10
	int m_numPlayers;                     // 0x14
	int m_nextId;                         // 0x18 (zeroed by the constructor, otherwise unused here)
	int m_lobbied;                        // 0x1c started from a lobby
	int m_state;                          // 0x20 eNetSessionState
	int m_localDpnid;                     // 0x24 DirectPlay id of the local player
	void(__cdecl* m_callback)(int*, int, int); // 0x28 passed to Initialise (used by the message handler)
	tNetPlayerGone m_playerGone;          // 0x2c called when a player is removed
	sNetProvider* m_providers;            // 0x30 "Network service providers"
	int m_maxProviders;                   // 0x34
	int m_numProviders;                   // 0x38
	int m_selectedProvider;               // 0x3c
	IDirectPlay8Address* m_hostAddress;         // 0x40 host address (provider only), passed to EnumHosts
	IDirectPlay8Address* m_deviceAddress;         // 0x44 device address, passed to EnumHosts and Host
	DPNHANDLE m_enumHandle;               // 0x48 outstanding EnumHosts
	int m_enumCounter;                    // 0x4c EnumHosts async context
	sNetSession* m_sessions;              // 0x50 "Network sessions"
	int m_maxSessions;                    // 0x54
	int m_numSessions;                    // 0x58
	DPNHANDLE m_connectHandle;            // 0x5c outstanding Connect
	sNetDevice* m_devices;                // 0x60 "Network devices"
	int m_maxDevices;                     // 0x64
	int m_numDevices;                     // 0x68
	DWORD m_timeout;                      // 0x6c
	cNetPacketPool m_pool;                // 0x70
	cNetQueue m_queue;                    // 0x9c
	cNetSendTable m_sends;                // 0xc0
	volatile int m_listLock;              // 0xd4 spin lock around the session list
	int m_serverReady;                       // 0xd8
	int m_broadcasting;                        // 0xdc networked game active
	unsigned int m_waitFrame;             // 0xe0
	cController* m_waitRecord;      // 0xe4
	sDpnPlayer* m_waitPlayer;             // 0xe8
	int m_unk0xec;                        // 0xec
	cNetHandleTable m_handles;            // 0xf0
};

// VTABLE: LEGORACERS2 0x535be8
class cNetworkManager : public cNetworkData {
public:
	cNetworkManager() {}

	virtual int Initialise(sNetInit* p_init, void(__cdecl* p_callback)(int*, int, int));  // 0x00 initialise
	virtual void SetDeadPlayerCallback(tNetPlayerGone p_callback);          // 0x04 set the "player gone" callback
	virtual void Shutdown();                                   // 0x08 shut down
	virtual int EnumerateDevices(int p_provider);                      // 0x0c enumerate devices of a provider
	virtual int GetDevices(char* p_names, int* p_count);         // 0x10 device names
	virtual int GetServiceProviders(sNetProviderInfo* p_out, int* p_count); // 0x14 provider names
	virtual int SelectServiceProvider(int p_provider, int p_count, char** p_values); // 0x18 select provider
	virtual void EnumerateSessions();                                   // 0x1c start enumerating sessions
	virtual void CancelSessionEnumeration();                                   // 0x20 stop enumerating
	virtual int GetSessions(sNetSessionInfo* p_out, int* p_count); // 0x24 session list
	virtual int CreateSession(const char* p_name);                  // 0x28 host a session
	virtual int ConnectToSession(int p_session);                       // 0x2c join a session
	virtual int CloseSession();                                    // 0x30 close the session
	virtual int CloseClient();                                    // 0x34 close and re-initialise
	virtual int CloseServer();                                    // 0x38 terminate the session
	virtual void ServerIsReady(int p_value);                        // 0x3c
	virtual int IsServerReady();                                    // 0x40
	virtual int GetConnectionStatus();                                    // 0x44 session state
	virtual int TransmitMessage(void* p_data, int p_size, int p_flags, int p_target, int* p_out); // 0x48 send
	int FUN_004047a0(int p_id); // returns 0 (out of line; ICF group 0x4047a0, library_folds.txt)
	virtual int GetMessageStatus(int p_id);                // 0x4c state of a send
	virtual void FreeMessage(int p_id);               // 0x50 release a send
	virtual int Update();                          // 0x54 service
	virtual void SetPlayerInfo(char* p_name);             // 0x58 set the local player's name
	virtual sNetStats* GetStatistics(sNetStats* p_out);  // 0x5c send statistics
	virtual int GetLocalPlayerGameID();                          // 0x60 local game player id
	virtual int GetHostPlayerGameID();                          // 0x64 host game player id
	virtual void GetActiveGameIDs(int* p_ids, int* p_count); // 0x68 player ids
	virtual void RegisterController(int p_id, cController* p_record); // 0x6c attach a controller record
	virtual void BroadcastControlData(cController* p_record, sRawInput* p_state, unsigned int p_frame); // 0x70 send input
	virtual void RequestControlData(cController* p_record, int p_value); // 0x74
	virtual int IsFrameAvailable(cController* p_record, unsigned int p_frame); // 0x78
	virtual void StopForData(cController* p_record, unsigned int p_frame); // 0x7c
	virtual int AreWeBroadcastingControlData();                          // 0x80 networked game active
	virtual void SetBroadcastingControlData(int p_value);              // 0x84

	HRESULT HandleMessage(void* p_context, DWORD p_type, void* p_message, int p_flag);
	HRESULT ProcessMessage(sNetEvent* p_event); // not decompiled
	void ProcessPacket(int* p_packet, int p_size, int p_sender);
	void SendPlayerId(int p_a, int p_b);
	void ProcessControlData(int* p_packet, int p_sender);
	void ProcessControlDataRequest(int* p_packet, int p_sender);
	int CheckForData(int p_unused);

	// 0x4b1xxx - 0x4b2xxx
	sDpnPlayer* AddPlayer();
	sDpnPlayer* FindPlayer(int p_dpnid);
	void RemovePlayer(int p_dpnid);
	sNetSession* AddSession();
	void RemoveSession(sNetSession* p_session);
	int EnumerateServiceProviders();
	int GetPlayerDPNID(int p_id);
	int GetHostDPNID();
	sDpnPlayer* GetLocalPlayer();
	void SetPlayerGameID(int p_dpnid, int p_id);
	int GetLocalDPNID();

};

extern cNetworkManager NetworkManager; // 0x654768
extern cNetworkManager* gpNetworkManager; // 0x549fbc

#endif // NETWORK_H
