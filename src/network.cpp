// DirectPlay networking, compilation unit 0x4f2fb0 - 0x4f4910 (strings "DirectPlay peer info",
// "Asked to become the new host", "Network packets", "Network receive buffer"). The cNetworkManager
// class continues in the unit at 0x4b13e0 - 0x4b2940 (netsession.cpp). 0x4f2fb0 (jmp thunk) /
// 0x4f2fc0: compiler-generated dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e18),
// from maths.h. Not annotated.
//
// Not decompiled yet (over the size limit): 0x4f3100 (DirectPlay message handler, 1034 bytes)
// and 0x4f4190 (input frame exchange, 702 bytes).
#include "network.h"

#include "asmmem.h"
#include "camera.h"
#include "inputstate.h"
#include "collision.h"
#include "maths.h"
#include "memmanager.h"
#include "debug.h"

#include <string.h>

// The 8-byte header cNetPacketPool::CreatePacket puts in front of every packet it sends.
struct sNetPacketHeader {
	unsigned int m_size;        // 0x00 packet size, header included
	unsigned short m_checksum;  // 0x04 byte sum of the packet with this field zero
	unsigned short m_id;        // 0x06 send id
};

// A queued DPN_MSGID_RECEIVE: the message record, then the packet cNetQueue::Push copies behind it.
struct sQueuedReceive {
	DPNMSG_RECEIVE m_message;  // 0x00
	sNetPacketHeader m_header; // 0x18
	int m_data;                // 0x20 first dword of the game data
};

// UNSURE-NAME: the type word of the engine's own packets (all negative; other types go to the game's callback).
enum eNetPacketType {
	tPacketPlayerId = -1,            // a player's game id, answered with tPacketPlayerIdReply
	tPacketPlayerIdReply = -10,
	tPacketControlData = -100,       // one frame of controller state
	tPacketControlDataRequest = -1000
};

// tPacketPlayerId / tPacketPlayerIdReply.
struct sNetPlayerIdPacket {
	int m_type;
	int m_dpnid;     // whose id this is
	int m_playerId;  // its game-level player id
};

// tPacketControlDataRequest.
struct sNetRequestPacket {
	int m_type;
	int m_frame;
};

#pragma comment(lib, "winmm.lib")

int WINAPI GetQueuedMessageSize(DWORD p_type, int p_flag);

// FUNCTION: LEGORACERS2 0x4f2fd0
HRESULT WINAPI NetMessageHandler(PVOID p_context, DWORD p_type, PVOID p_message)
{
	return NetworkManager.HandleMessage(p_context, p_type, p_message, 0);
}

// FUNCTION: LEGORACERS2 0x4f2ff0
HRESULT WINAPI NetLobbyMessageHandler(PVOID p_context, DWORD p_type, PVOID p_message)
{
	NetworkManager.HandleMessage(p_context, p_type, p_message, 1);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3010
HRESULT cNetworkManager::HandleMessage(void* p_context, DWORD p_type, void* p_message, int p_flag)
{
	int size = GetQueuedMessageSize(p_type, p_flag);
	sNetEvent event = {p_context, p_type, p_message, size, p_flag};

	HRESULT result;
	if (size > 0) {
		m_queue.Push(&event);
		result = 0;
	} else {
		result = ProcessMessage(&event);
	}

	return result;
}

// Size of the message structure that must be queued rather than handled on the spot.
// FUNCTION: LEGORACERS2 0x4f3080
int WINAPI GetQueuedMessageSize(DWORD p_type, int p_flag)
{
	if (p_flag != 1) {
		switch (p_type) {
		case DPN_MSGID_CREATE_PLAYER:
		case DPN_MSGID_HOST_MIGRATE:
			return 0xc;
		case DPN_MSGID_DESTROY_PLAYER:
		case DPN_MSGID_TERMINATE_SESSION:
			return 0x10;
		case DPN_MSGID_CONNECT_COMPLETE:
		case DPN_MSGID_RECEIVE:
			return 0x18;
		case DPN_MSGID_SEND_COMPLETE:
			return 0x14;
		}
	}

	return 0;
}

// The DirectPlay message handler: called on the DirectPlay threads for the messages that need no
// queueing (and from the service routine for the queued ones).
// FUNCTION: LEGORACERS2 0x4f3100
HRESULT cNetworkManager::ProcessMessage(sNetEvent* p_event)
{
	if (p_event->m_flag == 1) {
		return 0;
	}

	switch (p_event->m_type) {
	case DPN_MSGID_CREATE_PLAYER: {
		DPNMSG_CREATE_PLAYER* message = (DPNMSG_CREATE_PLAYER*) p_event->m_message;
		DWORD bytes = 0;
		HRESULT result = m_peer->GetPeerInfo(message->dpnidPlayer, NULL, &bytes, 0);
		if (result == 0 || result == DPNERR_BUFFERTOOSMALL) {
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			DPN_PLAYER_INFO* info = (DPN_PLAYER_INFO*) mm->GetMemoryHigh(bytes, "DirectPlay peer info");
			ZERO_VARS(info, bytes, peerinfo)
			info->dwSize = sizeof(DPN_PLAYER_INFO);
			result = m_peer->GetPeerInfo(message->dpnidPlayer, info, &bytes, 0);
			if (result == 0) {
				sDpnPlayer* player = AddPlayer();
				player->m_dpnid = message->dpnidPlayer;
				if (info->pwszName != NULL) {
					WideCharToMultiByte(0, 0, info->pwszName, -1, player->m_name, 0x1f, NULL, NULL);
				}
				player->m_seqAIndex = 0;
				player->m_seqBIndex = 0;
				unsigned int i = 0x40;
				while (i-- > 0) {
					player->m_seqB[i] = 0xffffffff;
					player->m_seqA[i] = 0xffffffff;
				}
				int id = m_nextId;
				m_nextId = id + 1;
				player->m_playerId = id;
				if (info->dwPlayerFlags & DPNPLAYER_HOST) {
					player->m_isHost = 1;
				}
				else {
					player->m_isHost = 0;
				}
				if ((info->dwPlayerFlags & DPNPLAYER_LOCAL) != 0) {
					m_localDpnid = message->dpnidPlayer;
				}
				else if (GetHostDPNID() == m_localDpnid) {
					SendPlayerId(message->dpnidPlayer, player->m_playerId);
				}
				cMemorySystem::GetMemorySys()->FreeMemory(info);
				return 0;
			}
		}
		break;
	}
	case DPN_MSGID_DESTROY_PLAYER:
		RemovePlayer(((DPNMSG_DESTROY_PLAYER*) p_event->m_message)->dpnidPlayer);
		return 0;
	case DPN_MSGID_HOST_MIGRATE:
		if (((DPNMSG_HOST_MIGRATE*) p_event->m_message)->dpnidNewHost == m_localDpnid) {
			MyPrintf("Asked to become the new host");
			return 0;
		}
		break;
	case DPN_MSGID_TERMINATE_SESSION:
		m_state = tSessionNone;
		return 0;

	case DPN_MSGID_INDICATE_CONNECT:
	case DPN_MSGID_ENUM_HOSTS_QUERY:
		if (m_serverReady == 0) {
			return E_FAIL;
		}
		break;
	case DPN_MSGID_ENUM_HOSTS_RESPONSE: {
		DPNMSG_ENUM_HOSTS_RESPONSE* message = (DPNMSG_ENUM_HOSTS_RESPONSE*) p_event->m_message;
		while (m_listLock == 1) {
		}
		m_listLock = 1;

		sNetSession* slot = 0;
		int i = 0;
		if (0 < m_numSessions) {
			sNetSession* session = m_sessions;
			for (; i < m_numSessions; i++, session++) {
				if (memcmp(&session->m_desc.guidInstance, &message->pApplicationDescription->guidInstance,
							sizeof(GUID)) == 0) {
					slot = &m_sessions[i];
					if (slot->m_host != 0) {
						slot->m_host->Release();
						slot->m_host = 0;
					}
					if (slot->m_device != 0) {
						slot->m_device->Release();
						slot->m_device = 0;
					}
					break;
				}
			}
		}
		if (slot == 0) {
			slot = AddSession();
		}

		if (slot != 0) {
			if (message->pAddressSender->Duplicate(&slot->m_host) != 0) {
				RemoveSession(slot);
				return 0;
			}
			if (message->pAddressDevice->Duplicate(&slot->m_device) != 0) {
				RemoveSession(slot);
				return 0;
			}
			const WCHAR* name = message->pApplicationDescription->pwszSessionName;
			if (name != NULL) {
				WideCharToMultiByte(0, 0, name, -1, slot->m_name, 0x7f, NULL, NULL);
			}
			memcpy(&slot->m_desc, message->pApplicationDescription, 0x48);
			slot->m_desc.pwszSessionName = 0;
			slot->m_desc.pwszPassword = 0;
		}
		m_listLock = 0;
		return 0;
	}
	case DPN_MSGID_CONNECT_COMPLETE: {
		DPNMSG_CONNECT_COMPLETE* message = (DPNMSG_CONNECT_COMPLETE*) p_event->m_message;
		m_connectHandle = 0;
		m_state = (message->hResultCode != 0) ? tSessionNone : tSessionHosting;
		return 0;
	}
	case DPN_MSGID_SEND_COMPLETE: {
		DPNMSG_SEND_COMPLETE* message = (DPNMSG_SEND_COMPLETE*) p_event->m_message;
		m_sends.CompleteSend((short) (int) message->pvUserContext, message->hResultCode);
		m_pool.FreePacket((short) (int) message->pvUserContext, 1);
		return 0;
	}
	case DPN_MSGID_RECEIVE: {
		char* message = (char*) p_event->m_message;
		sDpnPlayer* player = FindPlayer(((DPNMSG_RECEIVE*) message)->dpnidSender);
		int* data = &((sQueuedReceive*) message)->m_data;
		if (player != 0 && m_callback != 0) {
			if (*data < 0) {
				ProcessPacket(data, ((DPNMSG_RECEIVE*) message)->dwReceiveDataSize - sizeof(sNetPacketHeader), player->m_playerId);
				return 0;
			}
			m_callback(data, ((DPNMSG_RECEIVE*) message)->dwReceiveDataSize - sizeof(sNetPacketHeader), player->m_playerId);
		}
		break;
	}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3550
void cNetworkManager::ProcessPacket(int* p_packet, int p_size, int p_sender)
{
	sNetPlayerIdPacket* idPacket = (sNetPlayerIdPacket*) p_packet;
	switch (p_packet[0]) {
	case tPacketControlData:
		ProcessControlData(p_packet, p_sender);
		return;
	case tPacketControlDataRequest:
		ProcessControlDataRequest(p_packet, p_sender);
		return;
	case tPacketPlayerIdReply:
		SetPlayerGameID(idPacket->m_dpnid, idPacket->m_playerId);
		return;
	case tPacketPlayerId:
		SetPlayerGameID(idPacket->m_dpnid, idPacket->m_playerId);
		if (GetLocalPlayerGameID() != idPacket->m_playerId) {
			sNetPlayerIdPacket reply;
			reply.m_type = tPacketPlayerIdReply;
			reply.m_playerId = GetLocalPlayerGameID();
			reply.m_dpnid = GetLocalDPNID();
			TransmitMessage(&reply, sizeof(reply), 3, idPacket->m_playerId, m_handles.Allocate());
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f3620
void cNetworkManager::SendPlayerId(int p_a, int p_b)
{
	sNetPlayerIdPacket packet;
	packet.m_type = tPacketPlayerId;
	packet.m_dpnid = p_a;
	packet.m_playerId = p_b;
	TransmitMessage(&packet, sizeof(packet), 0xb, p_b, m_handles.Allocate());
}

// 0x4047a0 is the shared "return 0" body (ICF; annotated once in third_party/strmbase/library_folds.txt).
// FUNCTION: LEGORACERS2 0x4047a0 FOLDED
int cNetworkManager::FUN_004047a0(int p_id)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3670
int cNetworkManager::TransmitMessage(void* p_data, int p_size, int p_flags, int p_target, int* p_out)
{
	DWORD sendFlags = DPNSEND_NOCOPY;
	int dpnid;
	char* packet;
	DPNHANDLE* handle;

	if (m_state != tSessionHosting) {
		return tSendFailed;
	}

	if (p_flags & 8) {
		dpnid = 0;
	}
	else if (p_flags & 0x10) {
		dpnid = GetHostDPNID();
	}
	else {
		dpnid = GetPlayerDPNID(p_target);
	}

	packet = m_pool.CreatePacket(p_data, p_size);
	if (!packet) {
		return tSendFailed;
	}

	if (p_flags & 4) {
		if (FUN_004047a0(dpnid) == 1) {
			return tSendSkipped;
		}
	}

	if (p_flags & 0x20) {
		handle = 0;
		sendFlags = DPNSEND_SYNC | DPNSEND_NOCOPY;
	}
	else {
		short packetId = ((sNetPacketHeader*) packet)->m_id;
		handle = &m_sends.AddSend(packetId)->m_handle;
	}

	if (p_flags & 1) {
		sendFlags |= DPNSEND_GUARANTEED | DPNSEND_COMPLETEONPROCESS;
	}
	if (!(p_flags & 2)) {
		sendFlags |= DPNSEND_NONSEQUENTIAL;
	}
	if (p_flags & 0x40) {
		sendFlags |= DPNSEND_NOLOOPBACK;
	}

	DPN_BUFFER_DESC desc;
	desc.dwBufferSize = ((sNetPacketHeader*) packet)->m_size;
	desc.pBufferData = (BYTE*) packet;
	unsigned int id = ((sNetPacketHeader*) packet)->m_id;
	*p_out = id;

	HRESULT result = m_peer->SendTo(dpnid, &desc, 1, m_timeout, (void*) id, handle, sendFlags);
	if (result != 0 && result != DPNSUCCESS_PENDING) {
		return tSendFailed;
	}

	int status;
	if (!handle) {
		status = tSendDone;
	}
	else {
		status = m_sends.GetStatus(*(short*) p_out);
	}

	return status;
}

// FUNCTION: LEGORACERS2 0x4f37d0
int cNetworkManager::GetMessageStatus(int p_id)
{
	return m_sends.GetStatus(p_id);
}

// FUNCTION: LEGORACERS2 0x4f37f0
void cNetworkManager::FreeMessage(int p_id)
{
	m_sends.Release(p_id);
	m_pool.FreePacket(p_id, 0);
}

// FUNCTION: LEGORACERS2 0x4f3820
void cNetPacketPool::Initialise(unsigned int p_a, int p_b, int p_c)
{
	p_a &= ~3;
	m_numSlots = p_a;
	p_c += 8;
	m_sizeA = p_c >> 1;
	int sizeC = p_b + 8;
	int quarter = (int) p_a >> 2;
	int half = (int) p_a >> 1;
	m_numB = half;
	int total = (m_sizeA + sizeC) * quarter + half * p_c;
	m_sizeB = p_c;
	m_sizeC = sizeC;
	m_numA = quarter;
	m_numC = m_numSlots >> 2;

	char* data = (char*) cMemorySystem::GetMemorySys()->GetMemory(total, "Network packets");
	int count = m_numSlots;
	m_buffer = data;
	sNetPoolSlot* slot = new sNetPoolSlot[count];
	m_slots = slot;

	int i;
	for (i = 0; i < m_numA; i++) {
		slot->m_inUse = 0;
		slot->m_size = m_sizeA;
		slot->m_data = data;
		slot++;
		data += m_sizeA;
	}
	for (i = 0; i < m_numB; i++) {
		slot->m_inUse = 0;
		slot->m_size = m_sizeB;
		slot->m_data = data;
		slot++;
		data += m_sizeB;
	}
	for (i = 0; i < m_numC; i++) {
		slot->m_inUse = 0;
		slot->m_size = m_sizeC;
		slot->m_data = data;
		slot++;
		data += m_sizeC;
	}
}

// FUNCTION: LEGORACERS2 0x4f3930
void cNetPacketPool::Shutdown()
{
	while (m_lock == 1) {
	}
	m_lock = 1;
	delete m_slots;
	m_slots = 0;
	cMemorySystem* memManager = cMemorySystem::GetMemorySys();
	memManager->FreeMemory(m_buffer);
	m_buffer = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3980
char* cNetPacketPool::CreatePacket(const void* p_data, unsigned int p_size)
{
	unsigned int total = p_size + sizeof(sNetPacketHeader);

	while (m_lock == 1) {
	}
	m_lock = 1;

	char* buffer = AllocateSlot(total);
	if (buffer) {
		m_nextId++;
		if (m_nextId < 0x10) {
			m_nextId = 0x10;
		}
		unsigned short id = m_nextId;
		((sNetPacketHeader*) buffer)->m_size = total;
		((sNetPacketHeader*) buffer)->m_id = id;

		char* dst = buffer + sizeof(sNetPacketHeader);
		COPY_VARS(dst, p_data, p_size, copy);

		int i;
		unsigned short sum = 0;
		((sNetPacketHeader*) buffer)->m_checksum = 0;
		for (i = 0; i < (int) ((sNetPacketHeader*) buffer)->m_size; i++) {
			sum += (unsigned char) buffer[i];
		}
		((sNetPacketHeader*) buffer)->m_checksum = sum;

	}

	m_lock = 0;
	return buffer;
}

// FUNCTION: LEGORACERS2 0x4f3a30
char* cNetPacketPool::AllocateSlot(int p_size)
{
	sNetPoolSlot* slot = m_slots;
	sNetPoolSlot* end = slot + m_numSlots;
	char* result = 0;

	if (p_size > m_sizeA) {
		slot += m_numA;
	}
	if (p_size > m_sizeB) {
		slot += m_numB;
	}

	for (; slot < end; slot++) {
		int & ref0 = slot->m_inUse; // UNSURE-REF: reference local reproduces original order; author intent unverified
		if (1 != ref0 && slot->m_size >= p_size) {
			ref0 = 1;
			result = slot->m_data;
			break;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4f3a90
void cNetPacketPool::FreePacket(short p_id, int p_unused)
{
	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetPoolSlot* slot = m_slots;
	sNetPoolSlot* end = slot + m_numSlots;

	if (slot < end) {
		while (1) {
			short id;
			if (slot->m_inUse == 1) {
				id = ((sNetPacketHeader*) slot->m_data)->m_id;
			}
			else {
				id = 0;
			}
			if (id == p_id) {
				break;
			}
			slot++;
			if (slot >= end) {
				m_lock = 0;
				return;
			}
		}
		slot->m_inUse = 0;
	}

	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3b00
void sNetSendEntry::Cancel(IDirectPlay8Peer* p_peer)
{
	if (m_state == tSendPending) {
		p_peer->CancelAsyncOperation(m_handle, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4f3b20
void sNetSendEntry::Start(short p_id)
{
	m_id = p_id;
	m_time = timeGetTime();
	m_state = tSendPending;
}

// FUNCTION: LEGORACERS2 0x4f3b40
void cNetSendTable::Initialise(int p_count)
{
	m_count = p_count;
	m_used = 0;
	m_limit = (p_count / 4) * 3;
	m_entries = new sNetSendEntry[p_count];
}

// FUNCTION: LEGORACERS2 0x4f3ba0
void cNetSendTable::Shutdown(IDirectPlay8Peer* p_peer)
{ sNetSendEntry* entry;
	if (m_lock == (unsigned int) 1) do {
	} while ((unsigned int) 1 == m_lock);
	m_lock = 1; long i; entry = m_entries;
	{ i = 0; if (i < m_count) do {
		if (entry->m_state != (short) tSendFree) {
			entry->Cancel(p_peer);
			entry->m_id = 0;
			entry->m_handle = 0;
			entry->m_state = tSendFree;
		}
		i += 1; entry += 1; } while (i < m_count); }

	p_peer->CancelAsyncOperation(0, DPNCANCEL_SEND);
	delete m_entries;
	m_entries = 0;
	m_used = 0;
	m_count = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3c20
sNetSendEntry* cNetSendTable::AddSend(short p_id)
{
	sNetSendEntry* result = 0;

	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetSendEntry* entry = m_entries;
	for (int i = 0; i < m_count; i++, entry++) {
		if (entry->m_state == tSendFree) {
			m_used++;
			entry->Start(p_id);
			result = entry;
			break;
		}
	}

	m_lock = 0;
	return result;
}

// FUNCTION: LEGORACERS2 0x4f3c90
int cNetSendTable::CompleteSend(short p_id, int p_ok)
{
	int state = (p_ok != 0) + 2;

	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetSendEntry* entry = m_entries;
	for (int i = 0; i < m_count; i++, entry++) {
		if (entry->m_id == p_id) {
			entry->m_state = state;
			m_lock = 0;
			return 1;
		}
	}

	m_lock = 0;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3d00
int cNetSendTable::GetStatus(short p_id)
{
	int result = 0;

	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetSendEntry* entry = m_entries;
	for (int i = 0; i < m_count; i++, entry++) {
		if (entry->m_id == p_id) {
			result = entry->m_state;
			break;
		}
	}

	m_lock = 0;
	return result;
}

// FUNCTION: LEGORACERS2 0x4f3d60
void cNetSendTable::Release(short p_id)
{
	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetSendEntry* entry = m_entries;
	for (int i = 0; i < m_count; i++, entry++) {
		if (entry->m_id == p_id) {
			m_used--;
			entry->m_id = 0;
			entry->m_handle = 0;
			entry->m_state = tSendFree;
			break;
		}
	}

	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3dd0
void cNetSendTable::ReleaseOldest()
{
	DWORD now = timeGetTime();

	while (m_lock == 1) {
	}
	m_lock = 1;

	if (m_used > m_limit) {
		while (1) {
			int oldest = -1;
			unsigned int oldestAge = 0;
			int i = 0;
			sNetSendEntry* entry = m_entries;
			if (m_count <= 0) {
				break;
			}
			do {
				if (entry->m_state != tSendFree && oldestAge < now - entry->m_time) {
					oldestAge = now - entry->m_time;
					oldest = i;
				}
				i++;
				entry++;
			} while (i < m_count);
			if (oldest == -1) {
				break;
			}
			m_used--;
			entry = &m_entries[oldest];
			entry->m_id = 0;
			entry->m_handle = 0;
			entry->m_state = tSendFree;
			if (m_used <= m_limit) {
				m_lock = 0;
				return;
			}
		}
	}

	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3e70
void cNetQueue::Initialise(int p_size)
{
	char* buffer = (char*) cMemorySystem::GetMemorySys()->GetMemory(p_size, "Network receive buffer");
	m_write = buffer;
	m_read = buffer;
	m_buffer = buffer;
	m_end = buffer + p_size;
	m_size = p_size;
	m_count = 0;
	m_skipped = 0;
	m_used = 0;
}

// FUNCTION: LEGORACERS2 0x4f3eb0
void cNetQueue::Shutdown()
{
	while (m_lock == 1) {
	}
	m_lock = 1;
	cMemorySystem* memManager = cMemorySystem::GetMemorySys();
	memManager->FreeMemory(m_buffer);
	m_buffer = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3ef0
int cNetQueue::Reserve(int p_amount, int* p_total)
{
	if (*p_total + p_amount <= m_size) {
		*p_total += p_amount;
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3f20
int cNetQueue::Push(sNetEvent* p_event)
{
	int used;
	char* write;
	int total;
	unsigned int extraSize;
	int msgSize;
	void* extra;
	void* message;

	while (m_lock == 1) {
	}
	m_lock = 1;

	char* buffer = m_buffer;
	if (buffer == 0) {
		m_lock = 0;
		return 0;
	}

	extraSize = 0;
	msgSize = p_event->m_size;
	extra = 0;
	used = m_used;
	total = msgSize + 0x14;
	write = m_write;
	message = p_event->m_message;

	if (p_event->m_type == DPN_MSGID_RECEIVE) {
		DPNMSG_RECEIVE* receive = (DPNMSG_RECEIVE*) message;
		extra = receive->pReceiveData;
		extraSize = receive->dwReceiveDataSize;
		total += extraSize;
	}

	if ((unsigned int) (write + 4) > (unsigned int) m_end) {
		if (!Reserve(m_end - write, &used)) {
			m_lock = 0;
			return 0;
		}
		write = m_buffer;
	}
	if (!Reserve(4, &used)) {
		m_lock = 0;
		return 0;
	}

	*(int*) write = total;
	write += 4;
	if ((unsigned int) (write + total) > (unsigned int) m_end) {
		if (!Reserve(m_end - write, &used)) {
			m_lock = 0;
			return 0;
		}
		write = m_buffer;
	}
	if (!Reserve(total, &used)) {
		m_lock = 0;
		return 0;
	}

	char* body = write + 0x14;
	p_event->m_message = body;
	COPY_VARS(write, p_event, 0x14, copy0);
	write = body;
	COPY_VARS(write, message, msgSize, copy1);
	body += msgSize;
	write = body;
	if (0 < (int) extraSize) {
		COPY_VARS(write, extra, extraSize, copy2);
		body += extraSize;
	}

	m_write = body;
	m_used = used;
	m_count++;
	m_lock = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f40d0
int cNetQueue::Pop(sNetEvent** p_event)
{
	while (m_lock == 1) {
	}
	m_lock = 1;

	char* buffer = m_buffer;
	m_used -= m_skipped;
	m_skipped = 0;
	int read;
	if (buffer == 0 || (read = (int) m_read) == (int) m_write) {
		m_lock = 0;
		return 0;
	}

	unsigned int end = (unsigned int) m_end;
	if (read + 4U > end) {
		m_read = buffer;
		m_skipped = end - read;
	}

	int length = *(int*) m_read;
	int* next = (int*) m_read + 1;
	int skipped = m_skipped + 4;
	m_read = (char*) next;
	m_skipped = skipped;
	if ((unsigned int) next + length > end) {
		m_read = buffer;
		m_skipped = (skipped - (int) next) + end;
	}

	*p_event = (sNetEvent*) m_read;
	m_read += length;
	m_skipped += length;
	m_count--;
	m_lock = 0;
	return 1;
}

// Sends the local controller state of one frame (packet type -100). A client sends it to the host
// only; the host sends it to everybody, then forwards the frames it holds for the remote players
// that have not been forwarded yet.
// FUNCTION: LEGORACERS2 0x4f4190
void cNetworkManager::BroadcastControlData(cController* p_record, sRawInput* p_state, unsigned int p_frame)
{
	sNetInputPacket packet;
	int handle;

	if (GetLocalPlayer() == 0) {
		return;
	}

	int host = GetHostPlayerGameID();
	if (GetLocalPlayerGameID() != host) {
		sDpnPlayer* self = GetLocalPlayer();
		if (self->WasSent(p_frame)) {
			return;
		}

		packet.m_frame = p_frame;
		packet.m_state = *p_state;
		packet.m_playerId = GetLocalPlayerGameID();
		int result = TransmitMessage(&packet, 0x10, 0x12, 0, &handle);
		if (result != tSendFailed && result != tSendSkipped) {
			GetLocalPlayer()->AddSent(p_frame);
		}
	}
	else {
		sDpnPlayer* self = GetLocalPlayer();
		if (self->WasSent(p_frame)) {
			goto forward;
		}

		packet.m_frame = p_frame;
		packet.m_state = *p_state;
		packet.m_playerId = GetLocalPlayerGameID();
		{
			int result = TransmitMessage(&packet, 0x10, 0x4a, 0, &handle);
			if (result != tSendFailed && result != tSendSkipped) {
				GetLocalPlayer()->AddSent(p_frame);
			}
		}

	forward:
		unsigned int latest = GetLocalPlayer()->LatestSent();

		for (int i = 0; i < m_numPlayers; i++) {
			if (m_players[i].m_isHost == 0) {
				sDpnPlayer* player = &m_players[i];
				unsigned int sent = player->LatestSent();
				unsigned int got = player->LatestReceived();

				unsigned int frameOffset = gpControlInterface->m_frameOffset;
				if (latest > frameOffset && got < latest - frameOffset) {
					StopForData(player->m_record, got + 1);
				}
				while (sent < got) {
					sent++;
					packet.m_frame = sent;
					packet.m_playerId = m_players[i].m_playerId;
					cController* record = m_players[i].m_record;
					packet.m_state = *record->GetData(sent);
					TransmitMessage(&packet, 0x10, 0x4a, 0, &handle);
				}
			}
		}
	}
}


// FUNCTION: LEGORACERS2 0x4f4450
void cNetworkManager::RequestControlData(cController* p_record, int p_value)
{
	sNetRequestPacket packet;
	int handle;
	packet.m_frame = p_value;
	int i = 0;
	int count = m_numPlayers;
	packet.m_type = tPacketControlDataRequest;

	if (0 < count) {
		sDpnPlayer* players = m_players;
		for (; i < count; i++) {
			if (players[i].m_record == p_record) {
				goto found;
			}
		}
	}
	return;

found:
	TransmitMessage(&packet, sizeof(packet), 2, m_players[i].m_playerId, &handle);
}

// FUNCTION: LEGORACERS2 0x4f44c0
void cNetworkManager::ProcessControlData(int* p_packet, int p_unused)
{
	sNetInputPacket* packet = (sNetInputPacket*) p_packet;
	sDpnPlayer* player;
	cController* controller;
	int i;
	for (i = 0; i < m_numPlayers; i++) {
		if (m_players[i].m_playerId == packet->m_playerId) {
			controller = m_players[i].m_record;
			player = &m_players[i];
			break;
		}
	}
	if (i < m_numPlayers) {
		controller->AddNewData(&packet->m_state, packet->m_frame, packet->m_frame);
		player->AddReceived(packet->m_frame);

		if (GetHostPlayerGameID() == GetLocalPlayerGameID()) {
			if (player->WasSent(packet->m_frame)) {
				return;
			}

			sNetInputPacket out = *packet;
			int handle;
			TransmitMessage(&out, 0x10, 0x4a, 0, &handle);
			player->AddSent(packet->m_frame);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f4600
void cNetworkManager::ProcessControlDataRequest(int* p_packet, int p_sender)
{
	sNetInputPacket packet;
	int handle;

	sNetRequestPacket* request = (sNetRequestPacket*) p_packet;
	sDpnPlayer* self = GetLocalPlayer();
	unsigned int latest = self->LatestSent();

	if (latest >= (unsigned int) request->m_frame) {
		packet.m_frame = request->m_frame;
		cController* record = GetLocalPlayer()->m_record;
		packet.m_state = *record->GetData(request->m_frame);
		packet.m_playerId = GetLocalPlayerGameID();
		TransmitMessage(&packet, 0x10, 2, p_sender, &handle);
	}
}

// FUNCTION: LEGORACERS2 0x4f46a0
int cNetworkManager::IsFrameAvailable(cController* p_record, unsigned int p_frame)
{
	int result = 1;
	for (int i = 0; i < m_numPlayers; i++) {
		if (m_players[i].m_record == p_record) {
			sDpnPlayer* player = &m_players[i];
			int n = 0x40;
			while (n--) {
				if (player->m_seqA[n] == p_frame) {
					return 1;
				}
			}
			result = 0;
			break;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4f4710
void cNetworkManager::StopForData(cController* p_record, unsigned int p_frame)
{
	int count = m_numPlayers;
	m_waitFrame = p_frame;
	m_waitPlayer = 0;
	int i = 0;
	m_waitRecord = p_record;

	if (0 < count) {
		sDpnPlayer* players = m_players;
		for (; i < count; i++) {
			if (players[i].m_record == p_record) {
				m_waitPlayer = &players[i];
				break;
			}
		}
	}

	if (m_waitPlayer) {
		gpControlInterface->FUN_004b8f40(1);
		gpControlInterface->StartRetry();
		while (!CheckForData(0)) {
			Update();
		}
		gpControlInterface->FUN_004b8f40(0);
	}
}

// FUNCTION: LEGORACERS2 0x4f47c0
int cNetworkManager::CheckForData(int p_unused)
{
	sDpnPlayer* player = m_waitPlayer;
	if (player == 0) {
		return 1;
	}

	unsigned int frame = m_waitFrame;
	int n = 0x40;
	while (n--) {
		if (player->m_seqA[n] == frame) {
			m_waitPlayer = 0;
			return 1;
		}
	}

	unsigned int seconds;
	unsigned int micros;
	gpControlInterface->GetRetryTime(&seconds, &micros);
	if (seconds > 0 || micros > 90000) {
		RequestControlData(m_waitRecord, m_waitFrame);
		gpControlInterface->StartRetry();
	}
	return 0;

found:
	m_waitPlayer = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f4870
void cNetHandleTable::Clear()
{
	for (int i = 0; i < 64; i++) {
		m_handle[i] = 0;
		m_used[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4890
int* cNetHandleTable::Allocate()
{
	int i;
	for (i = 0; i < 64; i++) {
		if (!m_used[i]) {
			goto found;
		}
	}
	return 0;

found:
	m_used[i] = 1;
	return &m_handle[i];
}

// FUNCTION: LEGORACERS2 0x4f48c0
void cNetHandleTable::FreeFinished()
{
	for (int i = 0; i < 64; i++) {
		if (m_used[i] == 1) {
			if (gpNetworkManager->GetMessageStatus(m_handle[i]) > tSendPending) {
				gpNetworkManager->FreeMessage(m_handle[i]);
				m_used[i] = 0;
			}
		}
	}
}
