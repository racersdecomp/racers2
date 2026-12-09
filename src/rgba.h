#ifndef RGBA_H
#define RGBA_H

// A colour in memory order red, green, blue, alpha (PS2 cRGBA, size 4): the argument of vizSetColour
// (0x4e8b40, PS2 vizSetColour(const cRGBA&)) and vzVertexPack::Build (0x5028f0, PS2 Build(int, cRGBA, ...)).
// SIZE 0x4
class cRGBA {
public:
	cRGBA() {}
	cRGBA(unsigned int p_rgb); // 0x474280: from 0xRRGGBB (not decompiled)
	cRGBA(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a) { Set(p_r, p_g, p_b, p_a); }

	// The one out-of-line copy is flushed after cLegoWheel::UpdatePhysics (0x44b3d0), where the ctor sits inside
	// the inlined sSurface ctor and this third level gets no budget.
	// FUNCTION: LEGORACERS2 0x44bda0
	cRGBA& Set(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
		return *this;
	}

	unsigned char m_r; // 0x00 Red
	unsigned char m_g; // 0x01 Green
	unsigned char m_b; // 0x02 Blue
	unsigned char m_a; // 0x03 Alpha
};

#endif // RGBA_H
