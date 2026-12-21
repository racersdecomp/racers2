#include "timer.h"

#include "maths.h"

#include <windows.h>

// match-only GUARD-PAD (rules D35, D37): 3 unused class-static declarations move the guard of this unit to the original
// .bss place. Likely stands in for class statics the original headers declared; remove when header work finds them.
struct sGuardPad {
	static int s_pad00, s_pad01, s_pad02;
};

#pragma comment(lib, "winmm.lib")

// 0x4b2940 (jmp thunk) / 0x4b2950: compiler-generated dynamic initialiser of this unit's copy of
// TWOPI (0x654c1c), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4b2960
cMDTimer* gpTimer()
{
	static cMDTimer MDTimer;
	return &MDTimer;
}

// 0x4b29a0: compiler-generated destructor thunk for MDTimer, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b29b0
cMDTimer::cMDTimer()
{
	m_Depth = 0;
	SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);

	LARGE_INTEGER freq;
	if (!QueryPerformanceFrequency(&freq)) {
		unsigned long start = GetTimeInMilliSeconds();
		unsigned long now;
		do {
			now = GetTimeInMilliSeconds();
		} while (now == start);

		StartTiming();
		now += 250;
		while (start < now) {
			start = GetTimeInMilliSeconds();
		}
	}
	else {
		LARGE_INTEGER a;
		LARGE_INTEGER b;
		QueryPerformanceCounter(&a);
		b = a;
		do {
			QueryPerformanceCounter(&b);
		} while (b.QuadPart == a.QuadPart);

		StartTiming();
		__int64 end = b.QuadPart + freq.QuadPart / 4;
		while (a.QuadPart < end) {
			QueryPerformanceCounter(&a);
		}
	}

	m_TicksPerSec = StopTiming() * 4;

	float x = 1.0f;
	float y = 2.0f;
	float z = 3.0f;
	float w = 4.0f;
	float r;
	StartTiming();
	__asm {
		mov ecx, 100000
	speed_loop:
		fld x
		fmul y
		fadd z
		fsub w
		fstp r
		dec ecx
		jne speed_loop
	}

	__int64 ticks = StopTiming();
	m_Speed = ticks > 1000 ? (int) (10000000 / ticks) : 10000;

	SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
	ResetTimers();
}

// FUNCTION: LEGORACERS2 0x4b2b60
int cMDTimer::GetCPURating()
{
	return m_Speed;
}

// FUNCTION: LEGORACERS2 0x4b2b70
void cMDTimer::ResetTimers()
{
	m_Last = ReadTimeStampCounter();
	m_Start = m_Last;
}

// FUNCTION: LEGORACERS2 0x4b2b90
void cMDTimer::StartTiming()
{
	__asm {
		mov ecx, 0x10
		rdtsc
		mov ebx, this
		mov ecx, [ebx + 4]
		inc dword ptr [ebx + 4]
		lea ebx, [ebx + 8]
		mov [ebx + ecx * 8], eax
		mov [ebx + ecx * 8 + 4], edx
	}
}

// FUNCTION: LEGORACERS2 0x4b2bc0
__int64 cMDTimer::StopTiming()
{
	__int64 ticks;
	__asm {
		mov ecx, 0x10
		rdtsc
		mov ebx, this
		dec dword ptr [ebx + 4]
		mov ecx, [ebx + 4]
		lea ebx, [ebx + 8]
		sub eax, [ebx + ecx * 8]
		sbb edx, [ebx + ecx * 8 + 4]
		mov dword ptr [ticks], eax
		mov dword ptr [ticks + 4], edx
	}
	return ticks;
}

// FUNCTION: LEGORACERS2 0x4b2c00
__int64 cMDTimer::ReadTimeStampCounter()
{
	__int64 ticks;
	__asm {
		push eax
		push edx
		push ecx
		mov ecx, 0x10
		rdtsc
		pop ecx
		mov dword ptr [ticks], eax
		mov dword ptr [ticks + 4], edx
		pop edx
		pop eax
	}
	return ticks;
}

// FUNCTION: LEGORACERS2 0x4b2c30
unsigned long cMDTimer::GetTimeInMilliSeconds() // one `jmp [timeGetTime]` in both builds: reccmp lists no row for it
{
	return timeGetTime();
}

// FUNCTION: LEGORACERS2 0x4b2c40
void cMDTimer::GetTimeInMicroSeconds(unsigned int* p_sec, unsigned int* p_usec)
{
	__int64 ticks = ReadTimeStampCounter() - m_Start;
	__int64 sec = ticks / m_TicksPerSec;
	__int64 usec = (ticks - sec * m_TicksPerSec) * 1000000 / m_TicksPerSec;
	*p_sec = (unsigned int) sec;
	*p_usec = (unsigned int) usec;
}

// FUNCTION: LEGORACERS2 0x4b2cc0
__int64 cMDTimer::GetRelativeTimeInMicroSeconds()
{
	__int64 now = ReadTimeStampCounter();
	__int64 usec = (now - m_Last) * 1000000 / m_TicksPerSec;
	m_Last = now;
	return usec;
}

// STAND-IN (op290, research/discarded_imports_1220.md): the original pulls 2 KERNEL32 imports we have no caller for
// between this class's constructor and WinMain. The linker discards both (/OPT:REF). Names, bodies and the imports
// (GetLocalTime, GetSystemTime) are invented; only the count and the range are evidenced.
void cMDTimer::GetLocalDate(SYSTEMTIME* p_time)
{
	GetLocalTime(p_time);
}

// STAND-IN (op290): see GetLocalDate.
void cMDTimer::GetUniversalDate(SYSTEMTIME* p_time)
{
	GetSystemTime(p_time);
}
