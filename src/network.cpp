// DirectPlay networking, compilation unit 0x4f2fb0 - 0x4f4910 (strings "DirectPlay peer info",
// "Asked to become the new host", "Network packets", "Network receive buffer"). The cNetwork
// class continues in the unit at 0x4b13e0 - 0x4b2940 (netsession.cpp). 0x4f2fb0 (jmp thunk) /
// 0x4f2fc0: compiler-generated dynamic initialiser of this unit's copy of g_twoPi (0x6e4e18),
// from maths.h. Not annotated.
//
// Not decompiled yet (over the size limit): 0x4f3100 (DirectPlay message handler, 1034 bytes)
// and 0x4f4190 (input frame exchange, 702 bytes).
#include "network.h"

#include "asmmem.h"
#include "camera.h"
#include "collision.h"
#include "maths.h"
#include "memmanager.h"

#include <string.h>

#pragma comment(lib, "winmm.lib")

int WINAPI FUN_004f3080(DWORD p_type, int p_flag);

// FUNCTION: LEGORACERS2 0x4f2fd0
HRESULT WINAPI FUN_004f2fd0(PVOID p_context, DWORD p_type, PVOID p_message)
{
	return g_network.FUN_004f3010(p_context, p_type, p_message, 0);
}

// FUNCTION: LEGORACERS2 0x4f2ff0
HRESULT WINAPI FUN_004f2ff0(PVOID p_context, DWORD p_type, PVOID p_message)
{
	g_network.FUN_004f3010(p_context, p_type, p_message, 1);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3010
HRESULT cNetwork::FUN_004f3010(void* p_context, DWORD p_type, void* p_message, int p_flag)
{
	int size = FUN_004f3080(p_type, p_flag);
	sNetEvent event = {p_context, p_type, p_message, size, p_flag};

	if (size > 0) {
		m_queue.FUN_004f3f20(&event);
		return 0;
	}

	return FUN_004f3100(&event);
}

// Size of the message structure that must be queued rather than handled on the spot.
// FUNCTION: LEGORACERS2 0x4f3080
int WINAPI FUN_004f3080(DWORD p_type, int p_flag)
{
	if (p_flag != 1) {
		switch (p_type) {
		case 0xffff0007:
		case 0xffff000d:
			return 0xc;
		case 0xffff0009:
		case 0xffff0016:
			return 0x10;
		case 0xffff0005:
		case 0xffff0011:
			return 0x18;
		case 0xffff0014:
			return 0x14;
		}
	}

	return 0;
}

// The DirectPlay message handler: called on the DirectPlay threads for the messages that need no
// queueing (and from the service routine for the queued ones).
// FUNCTION: LEGORACERS2 0x4f3100
HRESULT cNetwork::FUN_004f3100(sNetEvent* p_event)
{
	if (p_event->m_flag == 1) {
		return 0;
	}

	switch (p_event->m_type) {
	case DPN_MSGID_CONNECT_COMPLETE: {
		DPNMSG_CONNECT_COMPLETE* message = (DPNMSG_CONNECT_COMPLETE*) p_event->m_message;
		m_connectHandle = 0;
		m_state = (message->hResultCode != 0) ? 0 : 2;
		return 0;
	}
	case DPN_MSGID_CREATE_PLAYER: {
		DPNMSG_CREATE_PLAYER* message = (DPNMSG_CREATE_PLAYER*) p_event->m_message;
		DWORD size = 0;
		HRESULT result = m_peer->GetPeerInfo(message->dpnidPlayer, NULL, &size, 0);
		if (result == 0 || result == DPNERR_BUFFERTOOSMALL) {
			cMemManager::GetInstance();
			DPN_PLAYER_INFO* info =
				(DPN_PLAYER_INFO*) cMemManager::GetInstance()->FUN_004a40d0(size, "DirectPlay peer info");
			memset(info, 0, size);
			info->dwSize = sizeof(DPN_PLAYER_INFO);
			result = m_peer->GetPeerInfo(message->dpnidPlayer, info, &size, 0);
			if (result == 0) {
				sNetPlayer* player = FUN_004b17e0();
				player->m_dpnid = message->dpnidPlayer;
				if (info->pwszName != NULL) {
					WideCharToMultiByte(0, 0, info->pwszName, -1, player->m_name, 0x1f, NULL, NULL);
				}
				player->m_seqAIndex = 0;
				player->m_seqBIndex = 0;
				volatile unsigned int* a = &player->m_seqA[63];
				int n = 0x40;
				do {
					a[0x40] = 0xffffffff;
					*a = 0xffffffff;
					n--;
					a--;
				} while (n != 0);
				int id = m_nextId;
				m_nextId = id + 1;
				player->m_playerId = id;
				if ((info->dwPlayerFlags & DPNPLAYER_HOST) == 0) {
					player->m_isHost = 0;
				}
				else {
					player->m_isHost = 1;
				}
				if ((info->dwPlayerFlags & DPNPLAYER_LOCAL) != 0) {
					m_localDpnid = message->dpnidPlayer;
					cMemManager::GetInstance();
					cMemManager::GetInstance()->Free(info);
					return 0;
				}
				if (FUN_004b26b0() == m_localDpnid) {
					FUN_004f3620(message->dpnidPlayer, player->m_playerId);
				}
				cMemManager::GetInstance();
				cMemManager::GetInstance()->Free(info);
				return 0;
			}
		}
		break;
	}
	case DPN_MSGID_DESTROY_PLAYER:
		FUN_004b1850(((DPNMSG_DESTROY_PLAYER*) p_event->m_message)->dpnidPlayer);
		return 0;
	case DPN_MSGID_INDICATE_CONNECT:
	case DPN_MSGID_ENUM_HOSTS_QUERY:
		if (m_gameFlag == 0) {
			return E_FAIL;
		}
		break;
	case DPN_MSGID_ENUM_HOSTS_RESPONSE: {
		DPNMSG_ENUM_HOSTS_RESPONSE* message = (DPNMSG_ENUM_HOSTS_RESPONSE*) p_event->m_message;
		while (m_listLock == 1) {
		}
		m_listLock = 1;

		sNetSession* slot = 0;
		bool found = false;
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
					found = true;
					break;
				}
			}
		}
		if (!found) {
			slot = FUN_004b1910();
		}

		if (slot != 0) {
			if (message->pAddressSender->Duplicate(&slot->m_host) != 0) {
				FUN_004b1960(slot);
				return 0;
			}
			if (message->pAddressDevice->Duplicate(&slot->m_device) != 0) {
				FUN_004b1960(slot);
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
	case DPN_MSGID_HOST_MIGRATE:
		if (((DPNMSG_HOST_MIGRATE*) p_event->m_message)->dpnidNewHost == m_localDpnid) {
			FUN_004ab3b0("Asked to become the new host");
			return 0;
		}
		break;
	case DPN_MSGID_RECEIVE: {
		char* message = (char*) p_event->m_message;
		sNetPlayer* player = FUN_004b1810(((DPNMSG_RECEIVE*) message)->dpnidSender);
		int* data = (int*) (message + 0x20);
		if (player != 0 && m_callback != 0) {
			if (*data < 0) {
				FUN_004f3550(data, ((DPNMSG_RECEIVE*) message)->dwReceiveDataSize - 8, player->m_playerId);
				return 0;
			}
			((void(__cdecl*)(int*, int, int)) m_callback)(
				data, ((DPNMSG_RECEIVE*) message)->dwReceiveDataSize - 8, player->m_playerId);
		}
		break;
	}
	case DPN_MSGID_SEND_COMPLETE: {
		DPNMSG_SEND_COMPLETE* message = (DPNMSG_SEND_COMPLETE*) p_event->m_message;
		m_sends.FUN_004f3c90((short) (int) message->pvUserContext, message->hResultCode);
		m_pool.FUN_004f3a90((short) (int) message->pvUserContext, 1);
		return 0;
	}
	case DPN_MSGID_TERMINATE_SESSION:
		m_state = 0;
		return 0;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3550
void cNetwork::FUN_004f3550(int* p_packet, int p_size, int p_sender)
{
	switch (p_packet[0]) {
	case -100:
		FUN_004f44c0(p_packet, p_sender);
		return;
	case -1000:
		FUN_004f4600(p_packet, p_sender);
		return;
	case -10:
		FUN_004b2790(p_packet[1], p_packet[2]);
		return;
	case -1:
		FUN_004b2790(p_packet[1], p_packet[2]);
		if (FUN_004b27d0() != p_packet[2]) {
			int reply[3];
			reply[0] = -10;
			reply[2] = FUN_004b27d0();
			reply[1] = FUN_004b27e0();
			FUN_004f3670(reply, 0xc, 3, p_packet[2], m_handles.FUN_004f4890());
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f3620
void cNetwork::FUN_004f3620(int p_a, int p_b)
{
	int packet[3];
	packet[0] = -1;
	packet[1] = p_a;
	packet[2] = p_b;
	FUN_004f3670(packet, 0xc, 0xb, p_b, m_handles.FUN_004f4890());
}

// FUNCTION: LEGORACERS2 0x4f3670
int cNetwork::FUN_004f3670(void* p_data, int p_size, unsigned char p_flags, int p_target, DPNHANDLE* p_out)
{
	DWORD sendFlags = 1;
	int dpnid;
	char* packet;
	DPNHANDLE* handle;

	if (m_state != 2) {
		return 3;
	}

	if (p_flags & 8) {
		dpnid = 0;
	}
	else if (p_flags & 0x10) {
		dpnid = FUN_004b26b0();
	}
	else {
		dpnid = FUN_004b2670(p_target);
	}

	packet = m_pool.FUN_004f3980(p_data, p_size);
	if (!packet) {
		return 3;
	}

	if (p_flags & 4) {
		if (((cUnk0x535fa0*) this)->FUN_004047a0((sUnk0x4f4eb0*) dpnid) == 1) {
			return 4;
		}
	}

	if (p_flags & 0x20) {
		handle = 0;
		sendFlags = 0x80000001;
	}
	else {
		handle = (DPNHANDLE*) ((char*) m_sends.FUN_004f3c20(*(short*) (packet + 6)) + 4);
	}

	if (p_flags & 1) {
		sendFlags |= 0xc;
	}
	if (!(p_flags & 2)) {
		sendFlags |= 0x10;
	}
	if (p_flags & 0x40) {
		sendFlags |= 0x20;
	}

	DPN_BUFFER_DESC desc;
	desc.dwBufferSize = *(DWORD*) packet;
	desc.pBufferData = (BYTE*) packet;
	*p_out = *(unsigned short*) (packet + 6);

	HRESULT result = m_peer->SendTo(
		dpnid, &desc, 1, m_timeout, (void*) *(unsigned short*) (packet + 6), handle, sendFlags
	);
	if (result != 0 && result != 0x15800e) {
		return 3;
	}

	if (!handle) {
		return 2;
	}

	return m_sends.FUN_004f3d00(*(short*) p_out);
}

// FUNCTION: LEGORACERS2 0x4f37d0
int cNetwork::FUN_004f37d0(int p_id)
{
	return m_sends.FUN_004f3d00(p_id);
}

// FUNCTION: LEGORACERS2 0x4f37f0
void cNetwork::FUN_004f37f0(int p_id)
{
	m_sends.FUN_004f3d60(p_id);
	m_pool.FUN_004f3a90(p_id, 0);
}

// FUNCTION: LEGORACERS2 0x4f3820
void cNetPacketPool::FUN_004f3820(unsigned int p_a, int p_b, int p_c)
{
	p_a &= ~3;
	m_numSlots = p_a;
	int quarter = (int) p_a >> 2;
	int half = (int) p_a >> 1;
	p_c += 8;
	m_sizeA = p_c >> 1;
	m_numB = half;
	int sizeC = p_b + 8;
	int total = (m_sizeA + sizeC) * quarter + half * p_c;
	m_sizeB = p_c;
	m_sizeC = sizeC;
	m_numA = quarter;
	m_numC = quarter;

	char* data = (char*) cMemManager::GetInstance()->Alloc(total, "Network packets");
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
void cNetPacketPool::FUN_004f3930()
{
	while (m_lock == 1) {
	}
	m_lock = 1;
	delete m_slots;
	m_slots = 0;
	cMemManager* memManager = cMemManager::GetInstance();
	memManager->Free(m_buffer);
	m_buffer = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3980
char* cNetPacketPool::FUN_004f3980(const void* p_data, unsigned int p_size)
{
	unsigned int total = p_size + 8;

	while (m_lock == 1) {
	}
	m_lock = 1;

	char* buffer = FUN_004f3a30(total);
	if (buffer) {
		m_nextId++;
		if (m_nextId < 0x10) {
			m_nextId = 0x10;
		}
		*(unsigned short*) (buffer + 6) = m_nextId;
		*(unsigned int*) buffer = total;

		char* dst = buffer + 8;
		COPY_VARS(dst, p_data, p_size, copy);

		int i;
		unsigned short sum = 0;
		*(unsigned short*) (buffer + 4) = 0;
		for (i = 0; i < *(int*) buffer; i++) {
			sum += (unsigned char) buffer[i];
		}
		*(unsigned short*) (buffer + 4) = sum;

		m_lock = 0;
		return buffer;
	}

	m_lock = 0;
	return buffer;
}

// FUNCTION: LEGORACERS2 0x4f3a30
char* cNetPacketPool::FUN_004f3a30(int p_size)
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
		int & ref0 = slot->m_inUse;
		if (1 != ref0 && slot->m_size >= p_size) {
			ref0 = 1;
			result = slot->m_data;
			break;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4f3a90
void cNetPacketPool::FUN_004f3a90(short p_id, int p_unused)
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
				id = *(short*) (slot->m_data + 6);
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
void sNetSendEntry::FUN_004f3b00(IDirectPlay8Peer* p_peer)
{
	if (m_state == 1) {
		p_peer->CancelAsyncOperation(m_handle, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4f3b20
void sNetSendEntry::FUN_004f3b20(short p_id)
{
	m_id = p_id;
	m_time = timeGetTime();
	m_state = 1;
}

// FUNCTION: LEGORACERS2 0x4f3b40
void cNetSendTable::FUN_004f3b40(int p_count)
{
	m_count = p_count;
	m_used = 0;
	m_limit = (p_count / 4) * 3;
	m_entries = new sNetSendEntry[p_count];
}

// FUNCTION: LEGORACERS2 0x4f3ba0
void cNetSendTable::FUN_004f3ba0(IDirectPlay8Peer* p_peer)
{ sNetSendEntry* entry;
	if (m_lock == (unsigned int) 1) do {
	} while ((unsigned int) 1 == m_lock);
	m_lock = 1; long i; entry = m_entries;
	{ i = 0; if (i < m_count) do {
		if (entry->m_state != (short) 0) {
			entry->FUN_004f3b00(p_peer);
			entry->m_id = 0;
			entry->m_handle = 0;
			entry->m_state = 0;
		}
		i += 1; entry += 1; } while (i < m_count); }

	p_peer->CancelAsyncOperation(0, 4);
	delete m_entries;
	m_entries = 0;
	m_used = 0;
	m_count = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3c20
sNetSendEntry* cNetSendTable::FUN_004f3c20(short p_id)
{
	sNetSendEntry* result = 0;

	while (m_lock == 1) {
	}
	m_lock = 1;

	sNetSendEntry* entry = m_entries;
	for (int i = 0; i < m_count; i++, entry++) {
		if (entry->m_state == 0) {
			m_used++;
			entry->FUN_004f3b20(p_id);
			result = entry;
			break;
		}
	}

	m_lock = 0;
	return result;
}

// FUNCTION: LEGORACERS2 0x4f3c90
int cNetSendTable::FUN_004f3c90(short p_id, int p_ok)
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
int cNetSendTable::FUN_004f3d00(short p_id)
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
void cNetSendTable::FUN_004f3d60(short p_id)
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
			entry->m_state = 0;
			break;
		}
	}

	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3dd0
void cNetSendTable::FUN_004f3dd0()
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
				if (entry->m_state != 0 && oldestAge < now - entry->m_time) {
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
			entry->m_state = 0;
			if (m_used <= m_limit) {
				m_lock = 0;
				return;
			}
		}
	}

	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3e70
void cNetQueue::FUN_004f3e70(int p_size)
{
	char* buffer = (char*) cMemManager::GetInstance()->Alloc(p_size, "Network receive buffer");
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
void cNetQueue::FUN_004f3eb0()
{
	while (m_lock == 1) {
	}
	m_lock = 1;
	cMemManager* memManager = cMemManager::GetInstance();
	memManager->Free(m_buffer);
	m_buffer = 0;
	m_lock = 0;
}

// FUNCTION: LEGORACERS2 0x4f3ef0
int cNetQueue::FUN_004f3ef0(int p_amount, int* p_total)
{
	if (*p_total + p_amount <= m_size) {
		*p_total += p_amount;
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f3f20
int cNetQueue::FUN_004f3f20(sNetEvent* p_event)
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

	write = m_write;
	extraSize = 0;
	msgSize = p_event->m_size;
	extra = 0;
	used = m_used;
	total = msgSize + 0x14;
	message = p_event->m_message;

	if (p_event->m_type == 0xffff0011) {
		DPNMSG_RECEIVE* receive = (DPNMSG_RECEIVE*) message;
		extra = receive->pReceiveData;
		extraSize = receive->dwReceiveDataSize;
		total += extraSize;
	}

	if ((unsigned int) (write + 4) > (unsigned int) m_end) {
		if (!FUN_004f3ef0(m_end - write, &used)) {
			m_lock = 0;
			return 0;
		}
		write = m_buffer;
	}
	if (!FUN_004f3ef0(4, &used)) {
		m_lock = 0;
		return 0;
	}

	*(int*) write = total;
	write += 4;
	if ((unsigned int) (write + total) > (unsigned int) m_end) {
		if (!FUN_004f3ef0(m_end - write, &used)) {
			m_lock = 0;
			return 0;
		}
		write = m_buffer;
	}
	if (!FUN_004f3ef0(total, &used)) {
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
int cNetQueue::FUN_004f40d0(sNetEvent** p_event)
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
void cNetwork::FUN_004f4190(cControllerRecord* p_record, sControllerState* p_state, unsigned int p_frame)
{
	struct {
		int m_type;
		int m_playerId;
		sUnk0x448750 m_state;
		unsigned int m_frame;
	} packet;
	DPNHANDLE handle;

	packet.m_type = -100;
	int axis = 0;
	do {
		packet.m_state.FUN_00448750(axis, 0);
		axis++;
	} while (axis < 2);
	packet.m_state.m_unk0x00 = 0;
	packet.m_state.m_buttons = 0;

	if (FUN_004b26f0() == 0) {
		return;
	}

	int host = FUN_004b27f0();
	if (FUN_004b27d0() != host) {
		volatile unsigned int* seq = &FUN_004b26f0()->m_seqB[63];
		int n = 0x3f;
		do {
			if (*seq == p_frame) {
				return;
			}
			seq--;
		} while (n-- != 0);

		packet.m_frame = p_frame;
		*(sControllerState*) &packet.m_state = *p_state;
		packet.m_playerId = FUN_004b27d0();
		int result = FUN_004f3670(&packet, 0x10, 0x12, 0, &handle);
		if (result != 3 && result != 4) {
			sNetPlayer* self = FUN_004b26f0();
			self->m_seqB[self->m_seqBIndex] = p_frame;
			self->m_seqBIndex++;
			if (self->m_seqBIndex == 0x40) {
				self->m_seqBIndex = 0;
			}
		}
	}
	else {
		volatile unsigned int* seq = &FUN_004b26f0()->m_seqB[63];
		int n = 0x3f;
		do {
			if (*seq == p_frame) {
				goto forward;
			}
			seq--;
		} while (n-- != 0);

		packet.m_frame = p_frame;
		*(sControllerState*) &packet.m_state = *p_state;
		packet.m_playerId = FUN_004b27d0();
		{
			int result = FUN_004f3670(&packet, 0x10, 0x4a, 0, &handle);
			if (result != 3 && result != 4) {
				sNetPlayer* self = FUN_004b26f0();
				self->m_seqB[self->m_seqBIndex] = p_frame;
				self->m_seqBIndex++;
				if (self->m_seqBIndex == 0x40) {
					self->m_seqBIndex = 0;
				}
			}
		}

	forward:
		seq = &FUN_004b26f0()->m_seqB[63];
		unsigned int latest = 0;
		int count = 0x40;
		do {
			if (latest < *seq && *seq != 0xffffffff) {
				latest = *seq;
			}
			count--;
			seq--;
		} while (count != 0);

		int i = 0;
		if (0 < m_numPlayers) {
			int offset = 0;
			do {
				sNetPlayer* player = (sNetPlayer*) ((char*) m_players + offset);
				if (player->m_isHost == 0) {
					unsigned int sent = 0;
					volatile unsigned int* a = &player->m_seqB[63];
					int c = 0x40;
					do {
						if (sent < *a && *a != 0xffffffff) {
							sent = *a;
						}
						c--;
						a--;
					} while (c != 0);

					unsigned int got = 0;
					a = &player->m_seqA[63];
					c = 0x40;
					do {
						if (got < *a && *a != 0xffffffff) {
							got = *a;
						}
						c--;
						a--;
					} while (c != 0);

					unsigned int frameOffset = g_unk0x54a330->m_frameOffset;
					if (frameOffset < latest && got < latest - frameOffset) {
						FUN_004f4710(player->m_record, got + 1);
					}
					while (sent < got) {
						sent++;
						player = (sNetPlayer*) ((char*) m_players + offset);
						packet.m_playerId = player->m_playerId;
						packet.m_frame = sent;
						*(sControllerState*) &packet.m_state = *player->m_record->FUN_004b7e40(sent);
						FUN_004f3670(&packet, 0x10, 0x4a, 0, &handle);
					}
				}
				i++;
				offset += 0x250;
			} while (i < m_numPlayers);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f4450
void cNetwork::FUN_004f4450(cControllerRecord* p_record, int p_value)
{
	int packet[2];
	packet[1] = p_value;
	int i = 0;
	int count = m_numPlayers;
	packet[0] = -1000;

	if (0 < count) {
		sNetPlayer* players = m_players;
		for (; i < count; i++) {
			if (players[i].m_record == p_record) {
				goto found;
			}
		}
	}
	return;

found:
	FUN_004f3670(packet, 8, 2, m_players[i].m_playerId, (DPNHANDLE*) &p_value);
}

// FUNCTION: LEGORACERS2 0x4f44c0
void cNetwork::FUN_004f44c0(int* p_packet, int p_unused)
{
	int* packet = p_packet;
	int i = 0;
	int count = m_numPlayers;
	sNetPlayer* player;

	if (0 < count) {
		sNetPlayer* search = m_players;
		do {
			if (search->m_playerId == packet[1]) {
				player = &m_players[i];
				p_packet = (int*) player->m_record;
				goto found;
			}
			i++;
			search++;
		} while (i < count);
	}
	player = (sNetPlayer*) p_packet;

found:
	if (i < count) {
		((cControllerRecord*) p_packet)->FUN_004b7f20((sControllerState*) (packet + 2), packet[3], packet[3]);
		player->m_seqA[player->m_seqAIndex] = packet[3];
		player->m_seqAIndex++;
		if (player->m_seqAIndex == 0x40) {
			player->m_seqAIndex = 0;
		}

		if (FUN_004b27f0() == FUN_004b27d0()) {
			int n = 0x3f;
			volatile unsigned int* seq = &player->m_seqB[63];
			do {
				if (*seq == (unsigned int) packet[3]) {
					return;
				}
				seq--;
			} while (n-- != 0);

			int out[4];
			out[0] = packet[0];
			out[1] = packet[1];
			out[2] = packet[2];
			out[3] = packet[3];
			FUN_004f3670(out, 0x10, 0x4a, 0, (DPNHANDLE*) &p_packet);
			player->m_seqB[player->m_seqBIndex] = packet[3];
			player->m_seqBIndex++;
			if (player->m_seqBIndex == 0x40) {
				player->m_seqBIndex = 0;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f4600
void cNetwork::FUN_004f4600(int* p_packet, int p_sender)
{
	sNetInputPacket packet;
	DPNHANDLE handle;

	volatile unsigned int* seq = &FUN_004b26f0()->m_seqB[63];
	unsigned int n = 0x40;
	unsigned int latest = 0;
	do {
		if (*seq > latest && *seq != 0xffffffff) {
			latest = *seq;
		}
		n--;
		seq--;
	} while (n > 0);

	packet.m_frame = p_packet[1];
	if (packet.m_frame <= latest) {
		packet.m_state = *FUN_004b26f0()->m_record->FUN_004b7e40(p_packet[1]);
		packet.m_playerId = FUN_004b27d0();
		FUN_004f3670(&packet, 0x10, 2, p_sender, &handle);
	}
}

// FUNCTION: LEGORACERS2 0x4f46a0
int cNetwork::FUN_004f46a0(cControllerRecord* p_record, unsigned int p_frame)
{
	int i = 0;
	int result = 1;

	if (0 < m_numPlayers) {
		sNetPlayer* players = m_players;
		for (; i < m_numPlayers; i++) {
			if (players[i].m_record == p_record) {
				goto found;
			}
		}
		return result;

	found:
		volatile unsigned int* seq = &players[i].m_seqA[63];
		int n = 0x3f;
		do {
			if (*seq == p_frame) {
				return 1;
			}
			seq--;
		} while (n-- != 0);
		result = 0;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4f4710
void cNetwork::FUN_004f4710(cControllerRecord* p_record, unsigned int p_frame)
{
	int count = m_numPlayers;
	m_waitFrame = p_frame;
	m_waitPlayer = 0;
	int i = 0;
	m_waitRecord = p_record;

	if (0 < count) {
		sNetPlayer* players = m_players;
		for (; i < count; i++) {
			if (players[i].m_record == p_record) {
				m_waitPlayer = &players[i];
				break;
			}
		}
	}

	if (m_waitPlayer) {
		g_unk0x54a330->FUN_004b8f40(1);
		g_unk0x54a330->FUN_004b9030();
		while (!FUN_004f47c0(0)) {
			FUN_004b2410();
		}
		g_unk0x54a330->FUN_004b8f40(0);
	}
}

// FUNCTION: LEGORACERS2 0x4f47c0
int cNetwork::FUN_004f47c0(int p_unused)
{
	sNetPlayer* player = m_waitPlayer;
	if (player == 0) {
		return 1;
	}

	unsigned int frame = m_waitFrame;
	volatile unsigned int* seq = (unsigned int*) ((char*) player + 0x144);
	for (int n = 0x3f; n >= 0; n--, seq--) {
		if (*seq == frame) {
			m_waitPlayer = 0;
			return 1;
		}
	}

	unsigned int seconds;
	unsigned int micros;
	g_unk0x54a330->FUN_004b9040(&seconds, &micros);
	if (seconds > 0 || micros > 90000) {
		FUN_004f4450(m_waitRecord, m_waitFrame);
		g_unk0x54a330->FUN_004b9030();
	}
	return 0;

found:
	m_waitPlayer = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4f4870
void cNetHandleTable::FUN_004f4870()
{
	for (int i = 0; i < 64; i++) {
		m_handle[i] = 0;
		m_used[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4890
DPNHANDLE* cNetHandleTable::FUN_004f4890()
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
void cNetHandleTable::FUN_004f48c0()
{
	for (int i = 0; i < 64; i++) {
		if (m_used[i] == 1) {
			if (((cNetwork*) g_unk0x549fbc)->FUN_004f37d0(m_handle[i]) > 1) {
				((cNetwork*) g_unk0x549fbc)->FUN_004f37f0(m_handle[i]);
				m_used[i] = 0;
			}
		}
	}
}
