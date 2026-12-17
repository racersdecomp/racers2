#ifndef MMTIMER_H
#define MMTIMER_H

#include <windows.h>
#include <mmsystem.h>

// Wrapper around the WINMM multimedia timer and named-mutex calls (0x4f4a00 - 0x4f4c30), used by the
// controller polling timer. g_pTimer points at the only instance, g_timer, while it is started.
// The class name is a guess.
// SIZE 0x04
class cMMTimer {
public:
	cMMTimer() : m_period(0) {}

	static int Start();   // point g_pTimer at g_timer and request the timer resolution
	int BeginPeriod();    // timeBeginPeriod
	static void Stop();   // release the resolution and clear g_pTimer
	void EndPeriod();     // timeEndPeriod
	int StartPeriodicEvent(MMRESULT* p_id, LPTIMECALLBACK p_callback, UINT p_delay); // timeSetEvent
	void KillPeriodicEvent(MMRESULT* p_id);                                          // timeKillEvent
	int CreateNamedMutex(LPCSTR p_name, HANDLE* p_mutex);                            // CreateMutexA
	void CloseMutex(HANDLE* p_mutex);                                                // CloseHandle
	HANDLE LockNamedMutex(LPCSTR p_name, int p_wait); // open and wait; 0 if it could not be taken
	void UnlockNamedMutex(HANDLE* p_mutex);           // release and close

	UINT m_period; // 0x00 timer resolution passed to timeBeginPeriod, 0 when not started
};

extern cMMTimer g_timer;
extern cMMTimer* g_pTimer;

#endif // MMTIMER_H
