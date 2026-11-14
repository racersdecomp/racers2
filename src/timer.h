#ifndef TIMER_H
#define TIMER_H

// High resolution timer built on the CPU time stamp counter (0x4b2940 - 0x4b2d00). The only
// instance is the function-local static returned by FUN_004b2960. The name cTimer is a guess.
// The rdtsc reads (0x4b2b90, 0x4b2bc0, 0x4b2c00) are hand-written inline assembly.
// The members are only 4-byte aligned in the original (m_depth at 0x04, not 0x08).
#pragma pack(push, 4)

// VTABLE: LEGORACERS2 0x535c74
// SIZE 0x74
class cTimer {
public:
	cTimer(); // no destructor: the atexit thunk 0x4b29a0 is an empty function

	virtual void VTable0x00();                                       // push the current tick count
	virtual __int64 VTable0x04();                                    // pop, returns ticks since the push
	virtual unsigned long VTable0x08();                              // timeGetTime
	virtual void VTable0x0c(unsigned int* p_sec, unsigned int* p_usec); // time since VTable0x14
	virtual __int64 VTable0x10();                                    // microseconds since the last call
	virtual void VTable0x14();                                       // reset
	virtual __int64 VTable0x18();                                    // returns 0
	virtual int VTable0x1c();                                        // CPU speed score (m_speed)

	__int64 FUN_004b2c00(); // read the time stamp counter

	int m_depth;          // 0x04 entries used in m_stack
	__int64 m_stack[10];  // 0x08
	__int64 m_ticksPerSec; // 0x58 time stamp counter frequency, measured by the constructor
	__int64 m_start;      // 0x60
	__int64 m_last;       // 0x68
	int m_speed;          // 0x70 10000000 / ticks for a 100000 iteration float loop, at most 10000
};

#pragma pack(pop)

cTimer* FUN_004b2960();

#endif // TIMER_H
