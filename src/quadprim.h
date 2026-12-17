#ifndef QUADPRIM_H
#define QUADPRIM_H

#include "maths.h"
#include "vec2.h"

// One vertex of a 4-vertex quad primitive handed to the renderer sink (used by cWeaponOilslick and cBonusVortex),
// 0x18 bytes. Separate from oilslick.h so bonusvortex.h does not pull in its headers.
// 32-bit colour, 0xAARRGGBB.
struct sOilColour {
	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

struct sOilVertex {
	// Written out so that the folded empty constructor has source lines when the linker keeps this copy.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sOilVertex() {}

	Vector m_pos;        // 0x00
	sOilColour m_colour; // 0x0c
	sPoint m_uv[1];       // 0x10 (an array of one: built through the vector constructor iterator, 0x409190)
};

// The first two fields sit in a base with its own constructor, which fixes the order of the stores around the
// vertex array's construction. Which fields formed the base in the original is a guess.
struct sOilQuadHead {
	sOilQuadHead(int p_type) : m_type(p_type) {}

	int m_type;  // 0x00 eRenderPrimitive (display.h sPrimitive). UNSURE-NAME
	int m_blend; // 0x04 eTransparencyType. UNSURE-NAME
};

// The quad handed to the render cache as a tPolygon entry (drawn as display.h's sPrimitive), 0x70 bytes.
struct sOilQuad : public sOilQuadHead {
	void SetColour(sOilColour p_col) // UNSURE-NAME
	{
		m_v[0].m_colour = p_col;
		m_v[1].m_colour = p_col;
		m_v[2].m_colour = p_col;
		m_v[3].m_colour = p_col;
	}
	sOilQuad() : sOilQuadHead(2), m_flags(0) {}

	short m_flags;     // 0x08 sPrimitive::m_flags (bit 7: m_texture is a raw slot). UNSURE-NAME
	int m_texture;     // 0x0c texture handle. UNSURE-NAME
	sOilVertex m_v[4]; // 0x10
};

#endif // QUADPRIM_H
