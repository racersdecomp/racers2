#ifndef BGRA_H
#define BGRA_H

#include "model.h"

// A colour in memory order blue, green, red, alpha (PS2 cBGRA, size 4). The user-declared constructor makes VC6
// return it through a hidden pointer (cRenderer::FUN_004be460's first stack argument).
class cBGRA {
public:
	cBGRA() {}
	// Channels given red first, stored red, green, blue, alpha (the faded skid-mark colour, 0x44c340).
	cBGRA(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_red = p_r;
		m_green = p_g;
		m_blue = p_b;
		m_alpha = p_a;
	}
	unsigned char m_blue;
	unsigned char m_green;
	unsigned char m_red;
	unsigned char m_alpha;
};

// sMaterialColourValue from a cBGRA (0..255 per channel). Inlined; the cBGRA temporary it is called with lives
// until the end of the call, so every int-to-float temporary of the body interferes with it (0x490e50, 0x4914b0).
inline void SetBGRA(sMaterialColourValue& p_dst, const cBGRA& p_c)
{
	p_dst.m_r = p_c.m_red * (1.0f / 255.0f);
	p_dst.m_g = p_c.m_green * (1.0f / 255.0f);
	p_dst.m_b = p_c.m_blue * (1.0f / 255.0f);
	p_dst.m_a = p_c.m_alpha * (1.0f / 255.0f);
}

#endif // BGRA_H
