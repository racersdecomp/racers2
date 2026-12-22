#ifndef TIMER_H
#define TIMER_H

// High resolution timer built on the CPU time stamp counter (0x4b2940 - 0x4b2d00). The only
// instance is the function-local static returned by gpTimer. The name cMDTimer is a guess.
// The rdtsc reads (0x4b2b90, 0x4b2bc0, 0x4b2c00) are hand-written inline assembly.
// The members are only 4-byte aligned in the original (m_Depth at 0x04, not 0x08).
#pragma pack(push, 4)

// VTABLE: LEGORACERS2 0x535c74
// SIZE 0x78
class cMDTimer {
public:
	cMDTimer(); // no destructor: the atexit thunk 0x4b29a0 is an empty function

	virtual void StartTiming();                                       // push the current tick count
	virtual __int64 StopTiming();                                    // pop, returns ticks since the push
	virtual unsigned long GetTimeInMilliSeconds();                              // timeGetTime
	virtual void GetTimeInMicroSeconds(unsigned int* p_sec, unsigned int* p_usec); // time since VTable0x14
	virtual __int64 GetRelativeTimeInMicroSeconds();                                    // microseconds since the last call
	virtual void ResetTimers();                                       // reset
	// FUNCTION: LEGORACERS2 0x4b2b50
	virtual __int64 GetVFrame() { return 0; }
	// FUNCTION: LEGORACERS2 0x4b2b60
	virtual int GetCPURating() { return m_Speed; }

	__int64 ReadTimeStampCounter(); // rdtsc. UNSURE-NAME
	// STAND-INs: discarded by the linker; names and bodies invented. The original pulls 2 KERNEL32 imports
	// between this class's constructor and WinMain.
	void GetLocalDate(struct _SYSTEMTIME* p_time);
	void GetUniversalDate(struct _SYSTEMTIME* p_time);

	int m_Depth;          // 0x04 entries used in m_stack
	__int64 m_Stack[10];  // 0x08
	__int64 m_TicksPerSec; // 0x58 time stamp counter frequency, measured by the constructor
	__int64 m_Start;      // 0x60
	__int64 m_Last;       // 0x68
	int m_Speed;          // 0x70 10000000 / ticks for a 100000 iteration float loop, at most 10000
	int m_Reserved;        // 0x74 not used by any function; the instance takes 0x78 bytes in the original UNSURE-NAME
};

#pragma pack(pop)

cMDTimer* gpTimer();

#endif // TIMER_H
