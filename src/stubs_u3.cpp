// Placeholder definitions for worker u3 (waterfall.cpp, the unit at 0x4ce3a0). Same rules as
// stubs.cpp: remove a stub when the real function arrives.

#include "particlepool.h"
#include "random.h"

// STUB: LEGORACERS2 0x43bcb0
float cRandomFloat::FUN_0043bcb0()
{
	m_seed = m_mul * m_seed + m_add;
	unsigned int bits = (m_seed & m_mask) | *(unsigned int*) &m_scale;
	return *(float*) &bits - 1.0f;
}

// STUB: LEGORACERS2 0x48b0c0
void sUnk0x67a318Node::FUN_0048b0c0(sColorBGRA p_color)
{
	m_unk0x1c = *(unsigned int*) &p_color;
}
