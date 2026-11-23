// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5371f4
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "display.h"
#include "maths.h"
#include "spriteclip.h"

// Compilation unit 0x4fb860 - 0x4fba10. 0x4fb860 (jmp thunk) / 0x4fb870: compiler-generated
// initialiser of this unit's DOUBLE_PI (0x6f9984), from maths.h. Not annotated.

// FUNCTION: LEGORACERS2 0x4fb880
int cDisplay::FUN_004fb880(sSpriteQuad* p_quad)
{
	float width = p_quad->m_x1 - p_quad->m_x0;
	float height = p_quad->m_y1 - p_quad->m_y0;
	float invWidth;
	float t;

	if (p_quad->m_unk0x40 != 0.0f) {
		return 0;
	}

	invWidth = width <= 0.0f ? 0.0f : 1.0f / width;
	// height is reused for its reciprocal: the original keeps both in one slot and that slot, the most
	// referenced float, takes the dead p_quad parameter slot (notes/vc6_layout.md A).
	height = height <= 0.0f ? 0.0f : 1.0f / height;

	if (p_quad->m_x0 < p_quad->m_clipX0) {
		t = (p_quad->m_clipX0 - p_quad->m_x0) * invWidth;

		if (t <= 0.0f) {
			return 0;
		}

		p_quad->m_x0 = p_quad->m_clipX0;
		p_quad->m_u0 = (p_quad->m_u1 - p_quad->m_u0) * t + p_quad->m_u0;
	}

	if (p_quad->m_x1 > p_quad->m_clipX1) {
		t = (p_quad->m_x1 - p_quad->m_clipX1) * invWidth;

		if (t <= 0.0f) {
			return 0;
		}

		p_quad->m_u1 = p_quad->m_u1 - (p_quad->m_u1 - p_quad->m_u0) * t;
		p_quad->m_x1 = p_quad->m_clipX1;
	}

	if (p_quad->m_y0 < p_quad->m_clipY0) {
		t = (p_quad->m_clipY0 - p_quad->m_y0) * height;

		if (t <= 0.0f) {
			return 0;
		}

		p_quad->m_y0 = p_quad->m_clipY0;
		p_quad->m_v0 = (p_quad->m_v1 - p_quad->m_v0) * t + p_quad->m_v0;
	}

	if (p_quad->m_y1 > p_quad->m_clipY1) {
		t = (p_quad->m_y1 - p_quad->m_clipY1) * height;

		if (t <= 0.0f) {
			return 0;
		}

		p_quad->m_y1 = p_quad->m_clipY1;
		p_quad->m_v1 = p_quad->m_v1 - (p_quad->m_v1 - p_quad->m_v0) * t;
	}

	return 1;
}
