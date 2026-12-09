#ifndef BGRA_H
#define BGRA_H

#include "model.h"

// A colour in memory order blue, green, red, alpha (PS2 cBGRA, size 4). The user-declared constructor makes VC6
// return it through a hidden pointer (cRenderer::FUN_004be460's first stack argument). No user copy constructor:
// by-value cBGRA arguments are pushed as a dword (0x4780b0 -> cGeyserObject::GetParticles, PS2 by value) and
// copies into inline setters stay in a register (dust puffs, flares, waterfall). One type for the particle colour
// (the former particlepool.h sColorBGRA, geyser.h sGeyserColor, starfx.h sStarColor ... twins).
class cBGRA {
public:
	cBGRA() {}
	// Channels given red first, stored in member (memory) order blue, green, red, alpha (start lights 0x40f0e0,
	// explosion debris 0x472900, the waterfall zero colour).
	cBGRA(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
		: m_blue(p_b), m_green(p_g), m_red(p_r), m_alpha(p_a)
	{
	}
	// From a packed 0xAARRGGBB value: one dword store (the shockwave sparks' 0xffff8000, 0x48ae20; the PS2 caller
	// also stores the packed word into the temporary).
	cBGRA(unsigned int p_packed) { *(unsigned int*) this = p_packed; }
	// Grey: one int in all four channels, in member order (worldsnow's lens sprite colour, the waterfall's
	// SetColour(0): four zero bytes stored in the argument slot, 0x4cf2b0, 0x4d0480). An int literal picks this one
	// and an unsigned literal (0xffff8000) the dword form above. Not 0x474280: that out-of-line packed-int
	// constructor is the explosion / screen-quad colour's (rgba.h cRGBA(unsigned int)).
	cBGRA(int p_grey) : m_blue(p_grey), m_green(p_grey), m_red(p_grey), m_alpha(p_grey) {}

	// From four bytes in R, G, B, A order (description data).
	void FUN_inline_SetRGBA(const unsigned char* p_rgba)
	{
		m_red = p_rgba[0];
		m_green = p_rgba[1];
		m_blue = p_rgba[2];
		m_alpha = p_rgba[3];
	}

	// Scales all four channels by p_scale / 256.
	void FUN_inline_Scale(unsigned int p_scale)
	{
		m_red = (m_red * p_scale) >> 8;
		m_green = (m_green * p_scale) >> 8;
		m_blue = (m_blue * p_scale) >> 8;
		m_alpha = (m_alpha * p_scale) >> 8;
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
