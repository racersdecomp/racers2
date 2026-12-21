#include "Engine/Core/maths.h"
#include "Engine/Collision/scShell.h"

// Compilation unit 0x4f50c0 - 0x4f5120. 0x4f50c0 (jmp thunk) / 0x4f50d0: compiler-generated
// initialiser of this unit's TWOPI (from maths.h), not annotated.

// FUNCTION: LEGORACERS2 0x4f50e0
scPhysics::scPhysics()
{
	m_Pos.x = 0.0f;
	m_Pos.y = 0.0f;
	m_Pos.z = 0.0f;

	unsigned int j = 0;
	unsigned int i = 0;

	for (unsigned int base = 0; base < 9; base += 3) {
		for (j = 0; j < 3; j++) {
			if (i == j) {
				(&m_Rot.m[0][0])[j + base] = 1.0f;
			} else {
				(&m_Rot.m[0][0])[j + base] = 0.0f;
			}
		}

		i++;
	}
}

extern "C" int __cdecl rand(void); // for the stand-ins

// STAND-IN (op320), size fitted (owner 12-21): PS2 scPhysics::PositionHasChanged is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Its section (240 bytes, 7 relocations) and its place decide which copy of a folded function survives; both are fitted,
// not evidence (notes/layout_rules.md section 12). The name and parameters are PS2's, the body is a reconstruction behind filler.
int scPhysics::PositionHasChanged(const Vector& p_pos, const Matrix& p_rot) const
{
	volatile int fill;

	rand(); rand(); rand(); rand(); rand(); rand();
	rand();
	fill++; fill++; fill++; fill++; fill++; fill++;
	fill++; fill++;

	if (m_Pos.x != p_pos.x || m_Pos.y != p_pos.y || m_Pos.z != p_pos.z) {
		return 1;
	}

	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			if (m_Rot.m[i][j] != p_rot.m[i][j]) {
				return 1;
			}
		}
	}

	return 0;
}
