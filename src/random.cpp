#include "random.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x4b9920/0x4b9930, g_twoPi at 0x679e44) and
// the empty atexit destructor of FUN_004b99b0's static (0x4b9a10).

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
	m_seed = ((cUnk0x54a330RandomView*) g_unk0x54a330)->FUN_004b8570();
}

// FUNCTION: LEGORACERS2 0x4b9980
cRandomInt::cRandomInt()
{
	m_mul = 0x19660d;
	m_add = 0x3c6ef35f;
	m_seed = 0;
	m_seed = ((cUnk0x54a330RandomView*) g_unk0x54a330)->FUN_004b8570();
}

// FUNCTION: LEGORACERS2 0x4b99b0
cRandom* FUN_004b99b0()
{
	if (!g_unk0x679e94) {
		static cRandom s_random;
		g_unk0x679e94 = &s_random;
	}

	return g_unk0x679e94;
}
