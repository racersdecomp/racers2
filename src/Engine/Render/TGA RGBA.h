#ifndef TGARGBA_H
#define TGARGBA_H

// One RGBA pixel of a TGA image (TGA Reader.h, cTGABitmap::GetPixelRGBA). Returned by value: it has
// constructors, so it comes back through a hidden pointer (the original's `ret 0xc` with two
// arguments, the result stored through the pointer and the pointer returned in eax). Only the units
// that use it include this header, so the widely included TGA Reader.h keeps its symbol count (rule G10).
// SIZE 0x4
struct sTgaRgba {
	sTgaRgba(unsigned int p_value) { *(unsigned int*) this = p_value; }
	sTgaRgba(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_R = p_r;
		m_G = p_g;
		m_B = p_b;
		m_A = p_a;
	}

	unsigned char m_R, m_G, m_B, m_A;
};

#endif // TGARGBA_H
