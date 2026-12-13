#include "random.h"
#include "controller.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x4b9920/0x4b9930, DOUBLE_PI at 0x679e44) and
// the empty atexit destructor of GetRandomWrapper's static (0x4b9a10).

// GLOBAL: LEGORACERS2 0x679e94
cRandom* g_unk0x679e94;

// FUNCTION: LEGORACERS2 0x4b9940
cRandomFloat::cRandomFloat()
{
	m_mul = 0x19660d;
	m_add = 0x3c6ef35f;
	m_scale = 1.0f;
	m_mask = 0x7fffff;
	m_seed = 0;
	m_seed = gpControlInterface->GetRealTimeInputFrame();
}

// FUNCTION: LEGORACERS2 0x4b9980
cRandomInt::cRandomInt()
{
	m_mul = 0x19660d;
	m_add = 0x3c6ef35f;
	m_seed = 0;
	m_seed = gpControlInterface->GetRealTimeInputFrame();
}

// FUNCTION: LEGORACERS2 0x4b99b0
cRandom* cRandom::GetRandomWrapper()
{
	if (!g_unk0x679e94) {
		// The name sets the .bss order (D9): the original has the guard $S4 before the object;
		// renaming this function or the type reorders them again (tools/staticorder.py).
		static cRandom s_rng;
		g_unk0x679e94 = &s_rng;
	}

	return g_unk0x679e94;
}
