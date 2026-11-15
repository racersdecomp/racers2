#include "goldenbrick.h"

// Stand-ins for code outside the golden brick unit (0x43b370). Remove each when its real unit lands.

// Lives in the cBonusVortex unit (0x439380). Faithful to the Ghidra decompilation: p_param == 0 sets
// the flag bits (1 << 1, 1 << 3 and 1 << 2 of m_flags, and 0x2000000 with bit 3), non-zero clears them.
// STUB: LEGORACERS2 0x439b50
void cGoldenBrick::FUN_00439b50(int p_param)
{
	unsigned int set = (p_param == 0);
	if (((m_flags >> 1) & 1) != set) {
		m_flags = (set << 1) | (m_flags & ~2u);
	}

	if (((m_flags >> 3) & 1) != set) {
		m_flags = (set << 3) | (m_flags & ~8u);
		if (set == 0) {
			m_flags |= 0x2000000;
		}
	}

	if (((m_flags >> 2) & 1) != set) {
		m_flags = (set << 2) | (m_flags & ~4u);
	}
}
