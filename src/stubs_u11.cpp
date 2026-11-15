#include "goldenbrick.h"

// Stand-ins for code outside the golden brick unit (0x43b370). Remove each when its real unit lands.

// 0x579128: float used for the dust sprite lifetime (frame rate scale). Not in any unit yet.
// GLOBAL: LEGORACERS2 0x579128
float g_unk0x579128;

// cSaveGame::FUN_004111b0 (gameprogress.cpp in worktree g15): returns 1 when the brick is not yet in
// the save game. Returns 0 here, so no brick is created until the real one is linked in.
// STUB: LEGORACERS2 0x4111b0
int cSaveGame::FUN_004111b0(cGoldenBrick* p_brick)
{
	return 0;
}

// STUB: LEGORACERS2 0x411230
void cSaveGame::FUN_00411230(cGoldenBrick* p_brick)
{
}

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
