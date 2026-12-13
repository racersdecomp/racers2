#ifndef QUADPRIM_H
#define QUADPRIM_H

#include "maths.h"
#include "vec2.h"

// One vertex of a 4-vertex quad primitive handed to the renderer sink (used by cWeaponOilslick and cBonusVortex),
// 0x18 bytes. Split out of oilslick.h so bonusvortex.h does not pull in oilslick / aisupervisor / cinematic headers.
// 32-bit colour, 0xAARRGGBB.
struct sOilColour {
	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

struct sOilVertex {
	// Written out (same code as the implicit one) so that the folded empty constructor has source lines when the
	// linker keeps this copy (tools/icffold.py).
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sOilVertex() {}

	Vector m_pos;        // 0x00
	sOilColour m_colour; // 0x0c
	sVec2 m_uv[1];       // 0x10 (an array of one: built through the vector constructor iterator, 0x409190)
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sOilQuadHead {
	sOilQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00; // 0x00: 2
	int m_unk0x04; // 0x04: 5
};

// The primitive handed to the renderer sink (cBonusSink::VTable0x00(3, 0, &quad, 100)), 0x70 bytes.
struct sOilQuad : public sOilQuadHead {
	void SetColour(sOilColour p_col) // op63: was a file-local copy in oilslick.cpp. UNSURE-NAME
	{
		m_v[0].m_colour = p_col;
		m_v[1].m_colour = p_col;
		m_v[2].m_colour = p_col;
		m_v[3].m_colour = p_col;
	}
	sOilQuad() : sOilQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;   // 0x08
	int m_unk0x0c;     // 0x0c: texture handle
	sOilVertex m_v[4]; // 0x10
};

#endif // QUADPRIM_H
