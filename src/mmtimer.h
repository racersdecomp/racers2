#ifndef MMTIMER_H
#define MMTIMER_H

#include <windows.h>
#include <mmsystem.h>

// Wrapper around the WINMM multimedia timer and a few named-mutex helpers (0x4f4a00 - 0x4f4c30).
// The only instance is g_unk0x6e4e64; g_unk0x6e4e6c points at it while it is started. The
// callers are the control-interface polling thread at 0x4b9500 / 0x4b9560 ("ATDControlInterfacePollMutex").
// The class name is a guess.
// SIZE 0x04
class cMMTimer {
public:
	cMMTimer() : m_period(0) {}

	static int FUN_004f4a40();                                                        // start
	int FUN_004f4a60();                                                               // timeBeginPeriod
	static void FUN_004f4ad0();                                                       // stop
	void FUN_004f4af0();                                                              // timeEndPeriod
	int FUN_004f4b10(MMRESULT* p_id, LPTIMECALLBACK p_callback, UINT p_delay);        // timeSetEvent
	void FUN_004f4b40(MMRESULT* p_id);                                                // timeKillEvent
	int FUN_004f4b60(LPCSTR p_name, HANDLE* p_mutex);                                 // CreateMutexA
	void FUN_004f4b90(HANDLE* p_mutex);                                               // CloseHandle
	HANDLE FUN_004f4bb0(LPCSTR p_name, int p_wait);                                   // open and lock
	void FUN_004f4c00(HANDLE* p_mutex);                                               // unlock and close

	UINT m_period; // 0x00 timer resolution passed to timeBeginPeriod, 0 when not started
};

extern cMMTimer g_unk0x6e4e64;
extern cMMTimer* g_unk0x6e4e6c;

#endif // MMTIMER_H
