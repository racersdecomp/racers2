#ifndef QUADPRIM_H
#define QUADPRIM_H

#include "maths.h"
#include "vec2.h"
#include "overlayprops.h" // cTextureRect

// One vertex of a 4-vertex quad primitive handed to the renderer sink (used by cWeaponOilslick and cBonusVortex),
// 0x18 bytes. Separate from oilslick.h so bonusvortex.h does not pull in its headers.
// 32-bit colour, 0xAARRGGBB.
struct sOilColour {
	unsigned char m_B; // 0x00
	unsigned char m_G; // 0x01
	unsigned char m_R; // 0x02
	unsigned char m_A; // 0x03
};

struct sOilVertex {
	// Written out so that the folded empty constructor has source lines when the linker keeps this copy.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sOilVertex() {}

	Vector m_Pos;        // 0x00
	sOilColour m_Colour; // 0x0c
	sPoint m_Uv[1];       // 0x10 (an array of one: built through the vector constructor iterator, 0x409190)
};

// The first two fields sit in a base with its own constructor, which fixes the order of the stores around the
// vertex array's construction. Which fields formed the base in the original is a guess.
struct sOilQuadHead {
	sOilQuadHead(int p_type) : m_Type(p_type) {}

	int m_Type;  // 0x00 eRenderPrimitive (display.h sPrimitive). UNSURE-NAME
	int m_Blend; // 0x04 eTransparencyType. UNSURE-NAME
};

// The quad handed to the render cache as a tPolygon entry (drawn as display.h's sPrimitive), 0x70 bytes.
struct sOilQuad : public sOilQuadHead {
	void SetColour(sOilColour p_col) // UNSURE-NAME
	{
		m_V[0].m_Colour = p_col;
		m_V[1].m_Colour = p_col;
		m_V[2].m_Colour = p_col;
		m_V[3].m_Colour = p_col;
	}
	// The texture and the two corners of its uv rectangle (PS2 expands it from a cTextureRect temporary). UNSURE-NAME
	void SetTextureRect(const cTextureRect& r)
	{
		m_Texture = r.Page;
		m_V[0].m_Uv[0].m_X = r.Uv[0].U;
		m_V[1].m_Uv[0].m_X = r.Uv[1].U;
		m_V[2].m_Uv[0].m_X = r.Uv[0].U;
		m_V[3].m_Uv[0].m_X = r.Uv[1].U;
		m_V[0].m_Uv[0].m_Y = r.Uv[0].V;
		m_V[1].m_Uv[0].m_Y = r.Uv[0].V;
		m_V[2].m_Uv[0].m_Y = r.Uv[1].V;
		m_V[3].m_Uv[0].m_Y = r.Uv[1].V;
	}
	sOilQuad() : sOilQuadHead(2), m_Flags(0) {}

	short m_Flags;     // 0x08 sPrimitive::m_flags (bit 7: m_texture is a raw slot). UNSURE-NAME
	int m_Texture;     // 0x0c texture handle. UNSURE-NAME
	sOilVertex m_V[4]; // 0x10
};

#endif // QUADPRIM_H
