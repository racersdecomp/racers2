#include "display.h"
#include "maths.h"
#include "overlayprops.h"

// Compilation unit 0x4fb860 - 0x4fba10. 0x4fb860 (jmp thunk) / 0x4fb870: compiler-generated
// initialiser of this unit's DOUBLE_PI (0x6f9984), from maths.h. Not annotated.

// Clips a sprite quad to its clip window, moving the texture coordinates with it. Returns 0 when nothing is
// left or the quad is rotated. A thiscall member: the caller 0x4df260 sets ecx (the body never reads it).
// FUNCTION: LEGORACERS2 0x4fb880
int cDisplay::ClipOverlay(sOverlayProps& p_props)
{
	float width = p_props.m_rect[1].m_x - p_props.m_rect[0].m_x;
	float height = p_props.m_rect[1].m_y - p_props.m_rect[0].m_y;
	float invWidth;
	float t;

	if (p_props.m_angle != 0.0f) {
		return 0;
	}

	invWidth = width <= 0.0f ? 0.0f : 1.0f / width;
	// height is reused for its reciprocal: the original keeps both in one slot and that slot, the most
	// referenced float, takes the dead p_props parameter slot (notes/vc6_layout.md A).
	height = height <= 0.0f ? 0.0f : 1.0f / height;

	if (p_props.m_rect[0].m_x < p_props.m_clip[0].m_x) {
		t = (p_props.m_clip[0].m_x - p_props.m_rect[0].m_x) * invWidth;

		if (t <= 0.0f) {
			return 0;
		}

		p_props.m_rect[0].m_x = p_props.m_clip[0].m_x;
		p_props.m_texture.m_uv[0].m_u = (p_props.m_texture.m_uv[1].m_u - p_props.m_texture.m_uv[0].m_u) * t + p_props.m_texture.m_uv[0].m_u;
	}

	if (p_props.m_rect[1].m_x > p_props.m_clip[1].m_x) {
		t = (p_props.m_rect[1].m_x - p_props.m_clip[1].m_x) * invWidth;

		if (t <= 0.0f) {
			return 0;
		}

		p_props.m_texture.m_uv[1].m_u = p_props.m_texture.m_uv[1].m_u - (p_props.m_texture.m_uv[1].m_u - p_props.m_texture.m_uv[0].m_u) * t;
		p_props.m_rect[1].m_x = p_props.m_clip[1].m_x;
	}

	if (p_props.m_rect[0].m_y < p_props.m_clip[0].m_y) {
		t = (p_props.m_clip[0].m_y - p_props.m_rect[0].m_y) * height;

		if (t <= 0.0f) {
			return 0;
		}

		p_props.m_rect[0].m_y = p_props.m_clip[0].m_y;
		p_props.m_texture.m_uv[0].m_v = (p_props.m_texture.m_uv[1].m_v - p_props.m_texture.m_uv[0].m_v) * t + p_props.m_texture.m_uv[0].m_v;
	}

	if (p_props.m_rect[1].m_y > p_props.m_clip[1].m_y) {
		t = (p_props.m_rect[1].m_y - p_props.m_clip[1].m_y) * height;

		if (t <= 0.0f) {
			return 0;
		}

		p_props.m_rect[1].m_y = p_props.m_clip[1].m_y;
		p_props.m_texture.m_uv[1].m_v = p_props.m_texture.m_uv[1].m_v - (p_props.m_texture.m_uv[1].m_v - p_props.m_texture.m_uv[0].m_v) * t;
	}

	return 1;
}
