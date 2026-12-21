#include "Engine/Core/maths.h"
#include "Engine/Windows/Multimedia Timer.h"

#pragma comment(lib, "winmm.lib")

// Compilation unit 0x4f4a00 - 0x4f4c30. The compiler-generated initialisers of TWOPI (from maths.h)
// and g_timer come first and are not annotated.

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e4e64
cMMTimer g_timer;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e4e6c
cMMTimer* g_pTimer = 0;

// FUNCTION: LEGORACERS2 0x4f4a40
int cMMTimer::Start()
{
	if (!g_pTimer) {
		g_pTimer = &g_timer;
		return g_timer.BeginPeriod();
	}

	return 1;
}

// Requests a timer resolution of max(wPeriodMin, 5) ms, capped at wPeriodMax.
// FUNCTION: LEGORACERS2 0x4f4a60
int cMMTimer::BeginPeriod()
{
	TIMECAPS caps;
	if (timeGetDevCaps(&caps, sizeof(caps)) != TIMERR_NOERROR) {
		return 0;
	}

	m_Period = min(max(caps.wPeriodMin, 5), caps.wPeriodMax);
	if (timeBeginPeriod(m_Period) != TIMERR_NOERROR) {
		m_Period = 0;
		return 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f4ad0
void cMMTimer::Stop()
{
	if (g_pTimer) {
		g_pTimer->EndPeriod();
		g_pTimer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4af0
void cMMTimer::EndPeriod()
{
	if (m_Period) {
		timeEndPeriod(m_Period);
		m_Period = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4b10
int cMMTimer::StartPeriodicEvent(MMRESULT* p_id, LPTIMECALLBACK p_callback, UINT p_delay)
{
	MMRESULT id = timeSetEvent(p_delay, m_Period, p_callback, 0, TIME_PERIODIC);
	*p_id = id;
	return id != 0;
}

// FUNCTION: LEGORACERS2 0x4f4b40
void cMMTimer::KillPeriodicEvent(MMRESULT* p_id)
{
	if (*p_id) {
		timeKillEvent(*p_id);
		*p_id = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4b60
int cMMTimer::CreateNamedMutex(LPCSTR p_name, HANDLE* p_mutex)
{
	HANDLE mutex = CreateMutexA(NULL, FALSE, p_name);
	*p_mutex = mutex;
	return mutex != NULL;
}

// FUNCTION: LEGORACERS2 0x4f4b90
void cMMTimer::CloseMutex(HANDLE* p_mutex)
{
	if (*p_mutex) {
		CloseHandle(*p_mutex);
	}
	*p_mutex = 0;
}

// FUNCTION: LEGORACERS2 0x4f4bb0
HANDLE cMMTimer::LockNamedMutex(LPCSTR p_name, int p_wait)
{
	DWORD timeout = 0;
	HANDLE mutex = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, p_name);
	if (mutex) {
		if (p_wait) {
			timeout = INFINITE;
		}

		if (WaitForSingleObject(mutex, timeout) != WAIT_OBJECT_0) {
			ReleaseMutex(mutex);
			CloseHandle(mutex);
			return 0;
		}
	}

	return mutex;
}

// FUNCTION: LEGORACERS2 0x4f4c00
void cMMTimer::UnlockNamedMutex(HANDLE* p_mutex)
{
	if (*p_mutex) {
		ReleaseMutex(*p_mutex);
		CloseHandle(*p_mutex);
		*p_mutex = 0;
	}
}
