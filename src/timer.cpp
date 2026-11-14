#include "timer.h"

#include "maths.h"

#include <windows.h>

#pragma comment(lib, "winmm.lib")

// 0x4b2940 (jmp thunk) / 0x4b2950: compiler-generated dynamic initialiser of this unit's copy of
// g_twoPi (0x654c1c), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4b2960
cTimer* FUN_004b2960()
{
	// GLOBAL: LEGORACERS2 0x654ba0
	static cTimer s_timer;
	return &s_timer;
}

// 0x4b29a0: compiler-generated destructor thunk for s_timer, registered with atexit.

// FUNCTION: LEGORACERS2 0x4b29b0
cTimer::cTimer()
{
	m_depth = 0;
	SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);

	LARGE_INTEGER freq;
	if (!QueryPerformanceFrequency(&freq)) {
		unsigned long start = VTable0x08();
		unsigned long now;
		do {
			now = VTable0x08();
		} while (now == start);

		VTable0x00();
		now += 250;
		while (start < now) {
			start = VTable0x08();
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

		VTable0x00();
		__int64 end = b.QuadPart + freq.QuadPart / 4;
		while (a.QuadPart < end) {
			QueryPerformanceCounter(&a);
		}
	}

	m_ticksPerSec = VTable0x04() * 4;

	float x = 1.0f;
	float y = 2.0f;
	float z = 3.0f;
	float w = 4.0f;
	float r;
	VTable0x00();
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

	__int64 ticks = VTable0x04();
	m_speed = ticks > 1000 ? (int) (10000000 / ticks) : 10000;

	SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
	VTable0x14();
}

// FUNCTION: LEGORACERS2 0x4b2b50
__int64 cTimer::VTable0x18()
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4b2b60
int cTimer::VTable0x1c()
{
	return m_speed;
}

// FUNCTION: LEGORACERS2 0x4b2b70
void cTimer::VTable0x14()
{
	m_last = FUN_004b2c00();
	m_start = m_last;
}

// FUNCTION: LEGORACERS2 0x4b2b90
void cTimer::VTable0x00()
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
__int64 cTimer::VTable0x04()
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
__int64 cTimer::FUN_004b2c00()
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
unsigned long cTimer::VTable0x08()
{
	return timeGetTime();
}

// FUNCTION: LEGORACERS2 0x4b2c40
void cTimer::VTable0x0c(unsigned int* p_sec, unsigned int* p_usec)
{
	__int64 ticks = FUN_004b2c00() - m_start;
	__int64 sec = ticks / m_ticksPerSec;
	__int64 usec = (ticks - sec * m_ticksPerSec) * 1000000 / m_ticksPerSec;
	*p_sec = (unsigned int) sec;
	*p_usec = (unsigned int) usec;
}

// FUNCTION: LEGORACERS2 0x4b2cc0
__int64 cTimer::VTable0x10()
{
	__int64 now = FUN_004b2c00();
	__int64 usec = (now - m_last) * 1000000 / m_ticksPerSec;
	m_last = now;
	return usec;
}
