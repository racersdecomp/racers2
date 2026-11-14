#ifndef NETWORK_H
#define NETWORK_H

#include <windows.h>
#include <dplay8.h>

#include "controller.h"

// DirectPlay networking (0x4f2fb0 - 0x4f4910). The network object g_unk0x654768 (class cNetwork,
// vtable 0x535be8) is split over two units: the rest of the class is at 0x4b14e0 - 0x4b2870. All
// names here are guesses from behaviour.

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
	void FUN_004f3820(unsigned int p_a, int p_b, int p_c);
	void FUN_004f3930();
	char* FUN_004f3980(const void* p_data, unsigned int p_size);
	char* FUN_004f3a30(int p_size);
	void FUN_004f3a90(short p_id, int p_unused);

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

// SIZE 0x10: one outstanding send.
struct sNetSendEntry {
	sNetSendEntry()
	{
		m_id = 0;
		m_handle = 0;
		m_state = 0;
	}

	void FUN_004f3b00(IDirectPlay8Peer* p_peer);
	void FUN_004f3b20(short p_id);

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
	void FUN_004f3b40(int p_count);
	void FUN_004f3ba0(IDirectPlay8Peer* p_peer);
	sNetSendEntry* FUN_004f3c20(short p_id);
	int FUN_004f3c90(short p_id, int p_ok);
	int FUN_004f3d00(short p_id);
	void FUN_004f3d60(short p_id);
	void FUN_004f3dd0();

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
	void FUN_004f3e70(int p_size);
	void FUN_004f3eb0();
	int FUN_004f3ef0(int p_amount, int* p_total);
	int FUN_004f3f20(sNetEvent* p_message);
	int FUN_004f40d0(sNetEvent** p_message);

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
	void FUN_004f4870();
	DPNHANDLE* FUN_004f4890();
	void FUN_004f48c0();

	DPNHANDLE m_handle[64];       // 0x00
	unsigned char m_used[64];     // 0x100
};

// Controller input packet, type -100.
struct sNetInputPacket {
	sNetInputPacket() : m_type(-100) {}

	int m_type;
	int m_playerId;
	sControllerState m_state;
	unsigned int m_frame;
};

// SIZE 0x250
struct sNetPlayer {
	int m_unk0x00;                   // 0x00
	int m_id;                        // 0x04
	char m_name[0x20];               // 0x08
	int m_unk0x28;                   // 0x28 set when the player is the host
	char m_unk0x2c[0x18];            // 0x2c
	cControllerRecord* m_record;     // 0x44
	unsigned int m_seqA[64];         // 0x48
	unsigned int m_seqB[64];         // 0x148
	int m_seqBIndex;                 // 0x248
	int m_seqAIndex;                 // 0x24c
};

class cNetwork {
public:
	virtual void FUN_004b1550();
	virtual void FUN_004b14e0();
	virtual void FUN_004b1700();
	virtual void FUN_004b1db0();
	virtual void FUN_004b2470();
	virtual void FUN_004b24f0();
	virtual void FUN_004b1fa0();
	virtual void FUN_004b1ee0();
	virtual void FUN_004b1f80();
	virtual void FUN_004b2580();
	virtual void FUN_004b2160();
	virtual void FUN_004b22c0();
	virtual void FUN_004b2340();
	virtual void FUN_004b23e0();
	virtual void FUN_004b2370();
	virtual void FUN_004b14f0();
	virtual void FUN_004b1500();
	virtual void FUN_004b1510();
	virtual int FUN_004f3670(void* p_data, int p_size, unsigned char p_flags, int p_target, DPNHANDLE* p_out); // 0x48 send
	virtual int FUN_004f37d0(short p_id);                // 0x4c state of a send
	virtual void FUN_004f37f0(short p_id);               // 0x50 release a send
	virtual void FUN_004b2410();                         // 0x54 service
	virtual void FUN_004b2730();
	virtual void FUN_004b28e0();
	virtual int FUN_004b27d0();                          // 0x60 local player id
	virtual int FUN_004b27f0();                          // 0x64 host player id
	virtual void FUN_004b2830();
	virtual void FUN_004b2870();
	virtual void FUN_004f4190(int p_a, unsigned int* p_b, unsigned int p_c); // 0x70 (not decompiled)
	virtual void FUN_004f4450(cControllerRecord* p_record, int p_value); // 0x74
	virtual int FUN_004f46a0(cControllerRecord* p_record, unsigned int p_frame); // 0x78
	virtual void FUN_004f4710(cControllerRecord* p_record, unsigned int p_frame); // 0x7c
	virtual void FUN_004b1520();
	virtual void FUN_004b1530();

	HRESULT FUN_004f3010(void* p_context, DWORD p_type, void* p_message, int p_flag);
	HRESULT FUN_004f3100(sNetEvent* p_event); // not decompiled
	void FUN_004f3550(int* p_packet, int p_size, int p_sender);
	void FUN_004f3620(int p_a, int p_b);
	void FUN_004f44c0(int* p_packet, int p_sender);
	void FUN_004f4600(int* p_packet, int p_sender);
	int FUN_004f47c0(int p_unused);

	// 0x4b1xxx - 0x4b2xxx, not in this unit
	int FUN_004b2670(int p_a);
	int FUN_004b26b0();
	sNetPlayer* FUN_004b26f0();
	void FUN_004b2790(int p_a, int p_b);
	int FUN_004b27e0();

	IDirectPlay8Peer* m_peer;             // 0x04
	void* m_unk0x08;                      // 0x08
	sNetPlayer* m_players;                // 0x0c "Network players", 0x250 each
	int m_maxPlayers;                     // 0x10
	int m_numPlayers;                     // 0x14
	int m_nextId;                         // 0x18
	int m_unk0x1c;                        // 0x1c
	int m_state;                          // 0x20 2: running
	int m_hostId;                         // 0x24
	void* m_callback;                     // 0x28
	char m_unk0x2c[0x40];                 // 0x2c
	DWORD m_timeout;                      // 0x6c
	cNetPacketPool m_pool;                // 0x70
	cNetQueue m_queue;                    // 0x9c
	cNetSendTable m_sends;                // 0xc0
	char m_unk0xd4[0xc];                  // 0xd4
	unsigned int m_waitFrame;             // 0xe0
	cControllerRecord* m_waitRecord;      // 0xe4
	sNetPlayer* m_waitPlayer;             // 0xe8
	int m_unk0xec;                        // 0xec
	cNetHandleTable m_handles;            // 0xf0
};

extern char g_unk0x654768[]; // the cNetwork object, 0x654768; not decompiled (see stubs.cpp)

#endif // NETWORK_H
