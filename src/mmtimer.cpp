#include "maths.h"
#include "mmtimer.h"

#pragma comment(lib, "winmm.lib")

// Compilation unit 0x4f4a00 - 0x4f4c30. 0x4f4a00 (jmp thunk) / 0x4f4a10: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e68), from maths.h. 0x4f4a20 / 0x4f4a30:
// constructor of g_unk0x6e4e64. Not annotated.

// GLOBAL: LEGORACERS2 0x6e4e64
cMMTimer g_unk0x6e4e64;

// GLOBAL: LEGORACERS2 0x6e4e6c
cMMTimer* g_unk0x6e4e6c;

// FUNCTION: LEGORACERS2 0x4f4a40
int cMMTimer::FUN_004f4a40()
{
	if (!g_unk0x6e4e6c) {
		g_unk0x6e4e6c = &g_unk0x6e4e64;
		return g_unk0x6e4e64.FUN_004f4a60();
	}

	return 1;
}

// Tail-called by FUN_004f4a40 (Ghidra merges the two). Picks a timer resolution of
// max(wPeriodMin, 5) ms, capped at wPeriodMax.
// FUNCTION: LEGORACERS2 0x4f4a60
int cMMTimer::FUN_004f4a60()
{
	TIMECAPS caps;
	if (timeGetDevCaps(&caps, sizeof(caps)) != TIMERR_NOERROR) {
		return 0;
	}

	m_period = min(max(caps.wPeriodMin, 5), caps.wPeriodMax);
	if (timeBeginPeriod(m_period) != TIMERR_NOERROR) {
		m_period = 0;
		return 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4f4ad0
void cMMTimer::FUN_004f4ad0()
{
	if (g_unk0x6e4e6c) {
		g_unk0x6e4e6c->FUN_004f4af0();
		g_unk0x6e4e6c = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4af0
void cMMTimer::FUN_004f4af0()
{
	if (m_period) {
		timeEndPeriod(m_period);
		m_period = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4b10
int cMMTimer::FUN_004f4b10(MMRESULT* p_id, LPTIMECALLBACK p_callback, UINT p_delay)
{
	MMRESULT id = timeSetEvent(p_delay, m_period, p_callback, 0, TIME_PERIODIC);
	*p_id = id;
	return id != 0;
}

// FUNCTION: LEGORACERS2 0x4f4b40
void cMMTimer::FUN_004f4b40(MMRESULT* p_id)
{
	if (*p_id) {
		timeKillEvent(*p_id);
		*p_id = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f4b60
int cMMTimer::FUN_004f4b60(LPCSTR p_name, HANDLE* p_mutex)
{
	HANDLE mutex = CreateMutexA(NULL, FALSE, p_name);
	*p_mutex = mutex;
	return mutex != NULL;
}

// FUNCTION: LEGORACERS2 0x4f4b90
void cMMTimer::FUN_004f4b90(HANDLE* p_mutex)
{
	if (*p_mutex) {
		CloseHandle(*p_mutex);
	}
	*p_mutex = 0;
}

// FUNCTION: LEGORACERS2 0x4f4bb0
HANDLE cMMTimer::FUN_004f4bb0(LPCSTR p_name, int p_wait)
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
void cMMTimer::FUN_004f4c00(HANDLE* p_mutex)
{
	if (*p_mutex) {
		ReleaseMutex(*p_mutex);
		CloseHandle(*p_mutex);
		*p_mutex = 0;
	}
}
