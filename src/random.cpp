#include "random.h"
#include "controller.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x4b9920/0x4b9930, DOUBLE_PI at 0x679e44) and
// the empty atexit destructor of GetRandomWrapper's static (0x4b9a10).

// GLOBAL: LEGORACERS2 0x679e94
cRandom* pRandomWrap;

// FUNCTION: LEGORACERS2 0x4b9940
cRandqfloat::cRandqfloat()
{
	a = 0x19660d;
	c = 0x3c6ef35f;
	one = 0x3f800000;
	mask = 0x7fffff;
	ran = 0;
	ran = gpControlInterface->GetRealTimeInputFrame();
}

// FUNCTION: LEGORACERS2 0x4b9980
cRandomInt::cRandomInt()
{
	m_Mul = 0x19660d;
	m_Add = 0x3c6ef35f;
	m_Seed = 0;
	m_Seed = gpControlInterface->GetRealTimeInputFrame();
}

// FUNCTION: LEGORACERS2 0x4b99b0
cRandom* cRandom::GetRandomWrapper()
{
	if (!pRandomWrap) {
		// The name sets the .bss order (D9): the original has the guard $S4 before the object;
		// renaming this function or the type reorders them again (tools/staticorder.py).
		static cRandom RandomWrap;
		pRandomWrap = &RandomWrap;
	}

	return pRandomWrap;
}
